#include "World/LOSafeArea.h"

#include "Components/BoxComponent.h"
#include "Components/TextRenderComponent.h"
#include "Components/PointLightComponent.h"
#include "Core/LOTypes.h"
#include "Engine/TargetPoint.h"
#include "EngineUtils.h"
#include "Player/LOCharacter.h"
#include "Player/LOPlayerController.h"
#include "Player/LOPlayerState.h"
#include "TimerManager.h"
#include "World/LOVehicle.h"

#define LOCTEXT_NAMESPACE "LastOutSafe"

// ---------------------------------------------------------------- Gate

ALOSafeGate::ALOSafeGate()
{
	Box = CreateDefaultSubobject<UBoxComponent>(TEXT("Box"));
	RootComponent = Box;
	Box->SetBoxExtent(BoxExtent);
	Box->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Box->SetCollisionResponseToAllChannels(ECR_Ignore);
	Box->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	Box->SetCollisionResponseToChannel(ECC_Vehicle, ECR_Overlap);
	Box->SetCollisionResponseToChannel(ECC_WorldDynamic, ECR_Overlap);
	Box->SetGenerateOverlapEvents(true);
	Box->SetCanEverAffectNavigation(false);
}

void ALOSafeGate::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	Box->SetBoxExtent(BoxExtent);
}

void ALOSafeGate::BeginPlay()
{
	Super::BeginPlay();
	if (HasAuthority())
	{
		Box->OnComponentBeginOverlap.AddDynamic(this, &ALOSafeGate::OnEnter);
		FTransform Ignored;
		if (!FindExit(GetActorLocation(), Ignored))
		{
			UE_LOG(LogLastOut, Warning, TEXT("GATE %s has no SafeGate_%s_In/_Out markers"), *GetName(), *GateName.ToString());
		}
	}
}

bool ALOSafeGate::FindExit(const FVector& From, FTransform& OutExit) const
{
	const FName InTag(*FString::Printf(TEXT("SafeGate_%s_In"), *GateName.ToString()));
	const FName OutTag(*FString::Printf(TEXT("SafeGate_%s_Out"), *GateName.ToString()));
	const AActor* In = nullptr;
	const AActor* Out = nullptr;
	for (TActorIterator<ATargetPoint> It(GetWorld()); It; ++It)
	{
		In = It->ActorHasTag(InTag) ? *It : In;
		Out = It->ActorHasTag(OutTag) ? *It : Out;
	}
	if (!In || !Out)
	{
		return false;
	}
	// Come out on the side you were not on.
	const AActor* Far = FVector::DistSquared(From, In->GetActorLocation()) < FVector::DistSquared(From, Out->GetActorLocation()) ? Out : In;
	OutExit = FTransform(FRotator(0.0, Far->GetActorRotation().Yaw, 0.0), Far->GetActorLocation());
	return true;
}

void ALOSafeGate::OnEnter(UPrimitiveComponent* Overlapped, AActor* Other, UPrimitiveComponent* OtherComp, int32 BodyIndex, bool bSweep, const FHitResult& Sweep)
{
	Consider(Other);
}

void ALOSafeGate::Consider(AActor* Other)
{
	// A rider is moved with the vehicle; only someone on foot goes through alone.
	if (const ALOCharacter* Walker = Cast<ALOCharacter>(Other))
	{
		if (Walker->IsDead())
		{
			return;
		}
		if (Walker->Vehicle)
		{
			// Seen through a rider when the vehicle body itself raises no overlaps; the driver takes everyone.
			if (Walker->Vehicle->IsDriver(Walker))
			{
				Pass(Walker->Vehicle);
			}
			return;
		}
	}
	else if (!Cast<ALOVehicle>(Other))
	{
		return;
	}
	Pass(Other);
}

void ALOSafeGate::Pass(AActor* Mover)
{
	const double Now = GetWorld()->GetTimeSeconds();
	for (auto It = Busy.CreateIterator(); It; ++It)
	{
		if (!It->Key.IsValid() || It->Value < Now)
		{
			It.RemoveCurrent();
		}
	}
	FTransform Exit;
	if (!HasAuthority())
	{
		return;
	}
	if (const double* Until = Busy.Find(Mover))
	{
		// Just came through: someone still standing in the opening when the pause ends goes through then.
		FTimerHandle Retry;
		GetWorldTimerManager().SetTimer(Retry, FTimerDelegate::CreateWeakLambda(this, [this, Weak = TWeakObjectPtr<AActor>(Mover)]()
		{
			if (AActor* Still = Weak.Get(); Still && Box->IsOverlappingActor(Still))
			{
				Consider(Still);
			}
		}), FMath::Max(0.05, *Until - Now + 0.05), false);
		return;
	}
	if (!FindExit(Mover->GetActorLocation(), Exit))
	{
		return;
	}
	Busy.Add(Mover, Now + FadeSeconds + 2.0);

	TArray<ALOCharacter*> People;
	if (ALOVehicle* Car = Cast<ALOVehicle>(Mover))
	{
		for (ALOCharacter* Rider : Car->Seats)
		{
			if (Rider)
			{
				People.Add(Rider);
			}
		}
	}
	else if (ALOCharacter* Walker = Cast<ALOCharacter>(Mover))
	{
		People.Add(Walker);
	}
	for (ALOCharacter* Person : People)
	{
		if (ALOPlayerController* PC = Person->GetController<ALOPlayerController>())
		{
			PC->ClientGateFade(FadeSeconds);
		}
	}
	UE_LOG(LogLastOut, Log, TEXT("GATE %s passes %s (%d aboard) to %s"), *GateName.ToString(), *Mover->GetName(), People.Num(), *Exit.GetLocation().ToCompactString());

	FTimerHandle Timer;
	GetWorldTimerManager().SetTimer(Timer, FTimerDelegate::CreateWeakLambda(this, [this, WeakMover = TWeakObjectPtr<AActor>(Mover), Exit]()
	{
		AActor* Mover = WeakMover.Get();
		if (!Mover)
		{
			return;
		}
		if (ALOVehicle* Car = Cast<ALOVehicle>(Mover))
		{
			// Riders are attached to the vehicle and come along.
			Car->SetActorLocationAndRotation(Exit.GetLocation() + FVector(0, 0, 40.0), Exit.GetRotation(), false, nullptr, ETeleportType::TeleportPhysics);
		}
		else if (ALOCharacter* Walker = Cast<ALOCharacter>(Mover); Walker && !Walker->Vehicle && !Walker->IsDead())
		{
			Walker->TeleportTo(Exit.GetLocation() + FVector(0, 0, 100.0), Exit.Rotator(), false, true);
			if (AController* Controller = Walker->GetController())
			{
				Controller->ClientSetRotation(Exit.Rotator());
			}
		}
		Busy.Add(Mover, GetWorld()->GetTimeSeconds() + 2.0);
	}), FMath::Max(0.05f, FadeSeconds), false);
}

// ---------------------------------------------------------------- Supply terminals

ALOSafeDesk::ALOSafeDesk()
{
	SetArtName(TEXT("SM_LO_KioskOchre"));
	StatusLight->SetLightColor(FLinearColor(1.f, 0.75f, 0.4f));
}

void ALOSafeDesk::OnConstruction(const FTransform& Transform)
{
	if (Sign)
	{
		Sign->SetText(Service == ELODeskService::Kit ? LOCTEXT("SignKit", "SUPPLY")
			: Service == ELODeskService::Stash ? LOCTEXT("SignStash", "CASH STASH") : LOCTEXT("SignBoard", "UNLOCKS"));
	}
	Super::OnConstruction(Transform);
}

FText ALOSafeDesk::GetInteractPrompt(const ALOCharacter* User) const
{
	return Service == ELODeskService::Kit ? LOCTEXT("UseKit", "Use the supply terminal")
		: Service == ELODeskService::Stash ? LOCTEXT("UseStash", "Open the Cash Stash") : LOCTEXT("UseBoard", "Check the unlock board");
}

bool ALOSafeDesk::CanInteract(const ALOCharacter* User, FText& OutReason) const
{
	const ALOPlayerState* PS = User ? User->GetPlayerState<ALOPlayerState>() : nullptr;
	OutReason = LOCTEXT("DeskCalm", "Settlers only. Mask off, off duty, no raid on you.");
	return PS && PS->IsProtectedSettler();
}

void ALOSafeDesk::OnInteractCompleted(ALOCharacter* User)
{
	if (ALOPlayerController* PC = User->GetController<ALOPlayerController>())
	{
		PC->ClientOpenPage(uint8(Service == ELODeskService::Kit ? ELOMenuPage::Kit : Service == ELODeskService::Stash ? ELOMenuPage::Stash : ELOMenuPage::Unlocks));
	}
}

#undef LOCTEXT_NAMESPACE
