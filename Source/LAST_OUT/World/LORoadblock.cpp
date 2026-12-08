#include "World/LORoadblock.h"

#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Components/PointLightComponent.h"
#include "Core/LOTypes.h"
#include "EngineUtils.h"
#include "Game/LOGameMode.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Net/UnrealNetwork.h"
#include "Player/LOCharacter.h"
#include "Player/LOPlayerController.h"
#include "Player/LOPlayerState.h"
#include "World/LOVehicle.h"

#define LOCTEXT_NAMESPACE "LastOut"

// ---------------------------------------------------------------- Roadblock and spike strip

ALORoadblock::ALORoadblock()
{
	PrimaryActorTick.bCanEverTick = true;
	bAlwaysRelevant = true;
	InitialLifeSpan = LifeSeconds;
	Sign->SetText(FText::GetEmpty());
	StatusLight->SetVisibility(false);
	// Vehicles sweep against it; the wheels only look for WorldStatic ground, so they never climb on top.
	Mesh->SetCollisionObjectType(ECC_WorldDynamic);
	Mesh->SetCollisionResponseToAllChannels(ECR_Block);
	Mesh->SetRelativeScale3D(FVector(0.5f, 4.f, 1.1f));
	SetArtName(TEXT("SM_LO_Roadblock"));
}

void ALORoadblock::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ALORoadblock, bSpikes);
	DOREPLIFETIME(ALORoadblock, Health);
}

void ALORoadblock::OnRep_Kind()
{
	if (bSpikes)
	{
		// Flat on the road: nothing stops against it, people walk over it.
		Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Mesh->SetRelativeScale3D(FVector(0.6f, 4.f, 0.06f));
		SetArtName(TEXT("SM_LO_SpikeStrip"));
		Art->SetStaticMesh(nullptr);
	}
	ApplyArt();
}

bool ALORoadblock::Place(ALOCharacter* Officer, FName ItemId, FText& OutReason)
{
	UWorld* World = Officer->GetWorld();
	const bool bSpikeStrip = ItemId == TEXT("SpikeStrip");
	const FRotator Facing(0, Officer->GetActorRotation().Yaw, 0);
	const FVector Ahead = Officer->GetActorLocation() + Facing.Vector() * 260.0;
	FHitResult Ground;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(LORoadblock), false, Officer);
	if (Officer->Vehicle || !World->LineTraceSingleByChannel(Ground, Ahead + FVector(0, 0, 80), Ahead - FVector(0, 0, 300), ECC_Visibility, Params) || Ground.ImpactNormal.Z < 0.85)
	{
		OutReason = LOCTEXT("NoRoomRoad", "Needs flat ground in front of you.");
		return false;
	}
	const FVector Base = Ground.ImpactPoint;
	// Room for a 4 m barrier across the way the officer faces.
	if (!bSpikeStrip && World->OverlapAnyTestByChannel(Base + FVector(0, 0, 70), Facing.Quaternion(), ECC_Pawn, FCollisionShape::MakeBox(FVector(30, 200, 50)), Params))
	{
		OutReason = LOCTEXT("NoRoomBarrier", "Something is in the way.");
		return false;
	}
	const FTransform At(Facing, Base + FVector(0, 0, bSpikeStrip ? 3.0 : 55.0));
	ALORoadblock* Block = World->SpawnActorDeferred<ALORoadblock>(ALORoadblock::StaticClass(), At, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (!Block)
	{
		return false;
	}
	Block->bSpikes = bSpikeStrip;
	Block->PlacedBy = Officer->GetPlayerState<ALOPlayerState>();
	Block->OnRep_Kind();
	Block->FinishSpawning(At);
	UE_LOG(LogLastOut, Log, TEXT("ROADBLOCK %s placed %s at %s"), *GetNameSafe(Officer->GetPlayerState()), *ItemId.ToString(), *Base.ToString());
	return true;
}

void ALORoadblock::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!HasAuthority() || !bSpikes)
	{
		return;
	}
	const FTransform& Strip = GetActorTransform();
	for (TActorIterator<ALOVehicle> It(GetWorld()); It; ++It)
	{
		// A wheel on the strip: the car's middle within half a car length of it, along its 4 m.
		const FVector Local = Strip.InverseTransformPositionNoScale(It->GetActorLocation());
		if (FMath::Abs(Local.X) < 180.0 && FMath::Abs(Local.Y) < 230.0 && FMath::Abs(Local.Z) < 200.0 && !Punctured.Contains(*It))
		{
			Punctured.Add(*It);
			It->Puncture(FlatSeconds);
		}
	}
}

FText ALORoadblock::GetInteractPrompt(const ALOCharacter* User) const
{
	const ALOPlayerState* PS = User ? User->GetPlayerState<ALOPlayerState>() : nullptr;
	if (PS && PS->PlayerRole == ELOPlayerRole::Bluefor)
	{
		return bSpikes ? LOCTEXT("TakeSpikes", "Pick up the spike strip") : LOCTEXT("TakeBarrier", "Pick up the roadblock");
	}
	return bSpikes ? LOCTEXT("DragSpikes", "Drag the spike strip off the road") : LOCTEXT("Barrier", "BLUEFOR checkpoint");
}

bool ALORoadblock::CanInteract(const ALOCharacter* User, FText& OutReason) const
{
	const ALOPlayerState* PS = User ? User->GetPlayerState<ALOPlayerState>() : nullptr;
	if (!PS || User->Vehicle)
	{
		return false;
	}
	if (PS->PlayerRole == ELOPlayerRole::Bluefor || (bSpikes && PS->PlayerRole == ELOPlayerRole::Raider))
	{
		return true;
	}
	OutReason = bSpikes ? LOCTEXT("SpikesNo", "Only officers and the masked touch police kit.") : LOCTEXT("BarrierNo", "A BLUEFOR checkpoint. Find another way, or hit it hard.");
	return false;
}

float ALORoadblock::GetInteractSecondsFor(const ALOCharacter* User) const
{
	const ALOPlayerState* PS = User ? User->GetPlayerState<ALOPlayerState>() : nullptr;
	return PS && PS->PlayerRole == ELOPlayerRole::Bluefor ? 2.f : 4.f;
}

void ALORoadblock::OnInteractCompleted(ALOCharacter* User)
{
	ALOPlayerState* PS = User ? User->GetPlayerState<ALOPlayerState>() : nullptr;
	if (!PS)
	{
		return;
	}
	if (PS->PlayerRole == ELOPlayerRole::Bluefor)
	{
		// Back into the kit, still police issue.
		FString Error;
		const FName ItemId = bSpikes ? FName(TEXT("SpikeStrip")) : FName(TEXT("Roadblock"));
		PS->Commit([ItemId](FLOProfile&, FLOInventoryData& Inv)
		{
			FLOItemInstance Item = FLOItemInstance::Make(ItemId, 1, false);
			Item.bFactionIssue = true;
			return Inv.TryAdd(Item);
		}, Error);
	}
	else if (ALOPlayerController* Placer = PlacedBy.IsValid() ? Cast<ALOPlayerController>(PlacedBy->GetOwner()) : nullptr)
	{
		Placer->ClientNotify(LOCTEXT("SpikesCleared", "Someone dragged your spike strip off the road."));
	}
	UE_LOG(LogLastOut, Log, TEXT("ROADBLOCK %s removed by %s"), bSpikes ? TEXT("spikes") : TEXT("barrier"), *PS->GetPlayerName());
	Destroy();
}

void ALORoadblock::Rammed(ALOVehicle* By, float Impact)
{
	if (bSpikes || IsActorBeingDestroyed())
	{
		return;
	}
	// Nudging does nothing; a car at full speed (1500) takes 70 off, so it holds once and breaks on the second hit.
	Health -= FMath::Max(0.f, Impact - 800.f) * 0.1f;
	if (Impact > 800.f)
	{
		UE_LOG(LogLastOut, Log, TEXT("ROADBLOCK rammed at %.0f, health %.0f"), Impact, Health);
	}
	if (Health <= 0.f)
	{
		if (ALOPlayerController* Placer = PlacedBy.IsValid() ? Cast<ALOPlayerController>(PlacedBy->GetOwner()) : nullptr)
		{
			Placer->ClientNotify(LOCTEXT("BarrierBroken", "A vehicle smashed through your roadblock."));
		}
		Destroy();
	}
}

// ---------------------------------------------------------------- Exit line

ALOExitLine::ALOExitLine()
{
	PrimaryActorTick.bCanEverTick = true;
	Box = CreateDefaultSubobject<UBoxComponent>(TEXT("Box"));
	RootComponent = Box;
	Box->SetBoxExtent(FVector(150, 700, 400));
	Box->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	// Every client needs to know which exits this server opened (map, compass, the gantry art).
	bReplicates = true;
	bAlwaysRelevant = true;
	SetNetUpdateFrequency(1.f);
}

void ALOExitLine::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ALOExitLine, bOpen);
}

void ALOExitLine::BeginPlay()
{
	Super::BeginPlay();
	if (HasAuthority())
	{
		ChooseRandomExits(GetWorld());
	}
	OnRep_Open();
}

void ALOExitLine::ChooseRandomExits(UWorld* World)
{
	static TWeakObjectPtr<UWorld> ChosenFor;
	if (ChosenFor.Get() == World)
	{
		return;
	}
	ChosenFor = World;
	TArray<ALOExitLine*> Random;
	for (TActorIterator<ALOExitLine> It(World); It; ++It)
	{
		if (It->bRandom)
		{
			Random.Add(*It);
		}
	}
	if (Random.IsEmpty())
	{
		return;
	}
	// Test hook (needs -LOTestHooks): -LOAllExits opens every random exit, for screenshots.
	const bool bAll = FParse::Param(FCommandLine::Get(), TEXT("LOTestHooks")) && FParse::Param(FCommandLine::Get(), TEXT("LOAllExits"));
	for (int32 i = Random.Num() - 1; i > 0; --i)
	{
		Random.Swap(i, FMath::RandRange(0, i));
	}
	const int32 Open = bAll ? Random.Num() : FMath::Min(Random.Num(), FMath::RandRange(1, 2));
	FString Names;
	for (int32 i = 0; i < Random.Num(); ++i)
	{
		Random[i]->bOpen = i < Open;
		Random[i]->OnRep_Open();
		Random[i]->ForceNetUpdate();
		if (i < Open)
		{
			Names += (Names.IsEmpty() ? TEXT("") : TEXT(", ")) + Random[i]->ExitName.ToString();
		}
	}
	UE_LOG(LogLastOut, Log, TEXT("EXITS random open: %s (%d of %d)"), *Names, Open, Random.Num());
}

void ALOExitLine::OnRep_Open()
{
	SetActorTickEnabled(bOpen);
	if (ArtTag.IsNone())
	{
		return;
	}
	for (TActorIterator<AActor> It(GetWorld()); It; ++It)
	{
		if (*It != this && It->ActorHasTag(ArtTag))
		{
			It->SetActorHiddenInGame(!bOpen);
			It->SetActorEnableCollision(bOpen);
		}
	}
}

bool ALOExitLine::IsNear(const UWorld* World, const FVector& Location)
{
	for (TActorIterator<ALOExitLine> It(World); It; ++It)
	{
		if (!It->bOpen)
		{
			continue;
		}
		const FVector Local = It->GetActorTransform().InverseTransformPositionNoScale(Location);
		const FVector Extent = It->Box->GetUnscaledBoxExtent() + FVector(600, 200, 200);
		if (FMath::Abs(Local.X) < Extent.X && FMath::Abs(Local.Y) < Extent.Y && FMath::Abs(Local.Z) < Extent.Z)
		{
			return true;
		}
	}
	return false;
}

void ALOExitLine::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Wait -= DeltaSeconds;
	if (!HasAuthority() || Wait > 0.f || !bOpen)
	{
		return;
	}
	Wait = 0.1f;
	ALOGameMode* GameMode = GetWorld()->GetAuthGameMode<ALOGameMode>();
	const FTransform& Line = GetActorTransform();
	const FVector Extent = Box->GetUnscaledBoxExtent();
	TArray<ALOCharacter*> Raiders;
	TSet<TWeakObjectPtr<ALOCharacter>> Now;
	for (TActorIterator<ALOCharacter> It(GetWorld()); It; ++It)
	{
		const FVector Local = Line.InverseTransformPositionNoScale(It->GetActorLocation());
		ALOPlayerController* PC = Cast<ALOPlayerController>(It->GetController());
		const ALOPlayerState* PS = It->GetPlayerState<ALOPlayerState>();
		if (!PC || !PS || It->IsDead() || FMath::Abs(Local.X) > Extent.X || FMath::Abs(Local.Y) > Extent.Y || FMath::Abs(Local.Z) > Extent.Z)
		{
			continue;
		}
		Now.Add(*It);
		if (PS->PlayerRole == ELOPlayerRole::Raider)
		{
			Raiders.Add(*It);
		}
		else if (!Inside.Contains(*It))
		{
			if (PS->PlayerRole == ELOPlayerRole::Bluefor)
			{
				PC->ClientNotify(LOCTEXT("ExitPost", "Your post is in the city. Hold the bridge or turn back."));
			}
			else
			{
				PC->ClientOpenPage(uint8(ELOMenuPage::Travel));
			}
		}
	}
	Inside = MoveTemp(Now);
	// Passengers before drivers: the driver's extraction takes the car (and its trunk) away.
	Raiders.Sort([](const ALOCharacter& A, const ALOCharacter& B) { return !(A.Vehicle && A.Vehicle->IsDriver(&A)) && (B.Vehicle && B.Vehicle->IsDriver(&B)); });
	for (ALOCharacter* Raider : Raiders)
	{
		ALOPlayerController* PC = Cast<ALOPlayerController>(Raider->GetController());
		UE_LOG(LogLastOut, Log, TEXT("EXITLINE %s crossed %s"), *GetNameSafe(Raider->GetPlayerState()), Raider->Vehicle ? TEXT("driving") : TEXT("on foot"));
		if (ALOVehicle* Ride = Raider->Vehicle)
		{
			Ride->Leave(Raider);
		}
		GameMode->CompleteExtraction(PC);
	}
}

#undef LOCTEXT_NAMESPACE
