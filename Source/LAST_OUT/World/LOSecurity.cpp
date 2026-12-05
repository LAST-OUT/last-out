#include "World/LOSecurity.h"

#include "Components/PointLightComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMesh.h"
#include "EngineUtils.h"
#include "Game/LOGameMode.h"
#include "Net/UnrealNetwork.h"
#include "Player/LOCharacter.h"
#include "Player/LOPlayerController.h"
#include "Player/LOPlayerState.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"

#define LOCTEXT_NAMESPACE "LastOut"

// ---------------------------------------------------------------- Alarm panel

ALOAlarmPanel::ALOAlarmPanel()
{
	bAlwaysRelevant = true;
	SetArtName(TEXT("SM_LO_AlarmPanel"));
	Mesh->SetRelativeScale3D(FVector(0.25f, 0.6f, 0.8f));
	Sign->SetText(LOCTEXT("SignAlarm", "ALARM"));
	StatusLight->SetLightColor(FLinearColor(1.f, 0.1f, 0.05f));
}

void ALOAlarmPanel::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ALOAlarmPanel, bCut);
}

FText ALOAlarmPanel::GetInteractPrompt(const ALOCharacter* User) const
{
	const ALOPlayerState* PS = User ? User->GetPlayerState<ALOPlayerState>() : nullptr;
	return PS && PS->PlayerRole == ELOPlayerRole::Bluefor ? LOCTEXT("AlarmFix", "Restore the alarm") : LOCTEXT("AlarmCut", "Cut the alarm");
}

bool ALOAlarmPanel::CanInteract(const ALOCharacter* User, FText& OutReason) const
{
	const ALOPlayerState* PS = User ? User->GetPlayerState<ALOPlayerState>() : nullptr;
	if (PS && PS->PlayerRole == ELOPlayerRole::Bluefor)
	{
		OutReason = LOCTEXT("AlarmFine", "The alarm is working.");
		return bCut;
	}
	if (!PS || !PS->bMaskOn)
	{
		OutReason = LOCTEXT("AlarmMask", "Put on a mask first.");
		return false;
	}
	OutReason = LOCTEXT("AlarmDone", "Already cut.");
	return !bCut;
}

void ALOAlarmPanel::OnInteractCompleted(ALOCharacter* User)
{
	ALOPlayerState* PS = User->GetPlayerState<ALOPlayerState>();
	SetCut(PS->PlayerRole != ELOPlayerRole::Bluefor);
	if (bCut)
	{
		GetWorld()->GetAuthGameMode<ALOGameMode>()->AddHeat(PS, 0.25f);
		GetWorld()->GetAuthGameMode<ALOGameMode>()->AddFeat(PS, LOBoard::AlarmCuts);
		GetWorldTimerManager().SetTimer(RestoreTimer, FTimerDelegate::CreateUObject(this, &ALOAlarmPanel::SetCut, false), FMath::Max(1.f, ULOGameSettings::Get().AlarmCutSeconds), false);
	}
	UE_LOG(LogLastOut, Log, TEXT("ALARM cut=%d by %s"), bCut, *PS->GetPlayerName());
}

void ALOAlarmPanel::SetCut(bool bNewCut)
{
	GetWorldTimerManager().ClearTimer(RestoreTimer);
	bCut = bNewCut;
	OnRep_Cut();
	ForceNetUpdate();
}

void ALOAlarmPanel::OnRep_Cut()
{
	// Signs do not exist on a dedicated server.
	if (!Sign || !StatusLight)
	{
		return;
	}
	StatusLight->SetIntensity(bCut ? 0.f : 12.f);
	Sign->SetText(bCut ? LOCTEXT("SignAlarmCut", "ALARM  CUT") : LOCTEXT("SignAlarm", "ALARM"));
}

bool ALOAlarmPanel::IsCutAt(const UWorld* World, const FVector& Location)
{
	const ALOAlarmPanel* Best = nullptr;
	double BestDistance = TNumericLimits<double>::Max();
	for (TActorIterator<ALOAlarmPanel> It(World); It; ++It)
	{
		const double Distance = FVector::Dist(It->GetActorLocation(), Location);
		if (Distance <= It->Radius && Distance < BestDistance)
		{
			Best = *It;
			BestDistance = Distance;
		}
	}
	return Best && Best->bCut;
}

// ---------------------------------------------------------------- Camera

ALOSecurityCamera::ALOSecurityCamera()
{
	bReplicates = true;
	bAlwaysRelevant = true;
	PrimaryActorTick.bCanEverTick = true;
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
	Mount = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mount"));
	RootComponent = Mount;
	Mount->SetStaticMesh(Cube.Object);
	Mount->SetRelativeScale3D(FVector(0.15f, 0.15f, 0.15f));
	Head = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Head"));
	Head->SetupAttachment(Mount);
	Head->SetUsingAbsoluteScale(true);
	Head->SetStaticMesh(Cube.Object);
	Head->SetRelativeScale3D(FVector(0.5f, 0.22f, 0.22f));
	Art = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Art"));
	Art->SetupAttachment(Head);
	Art->SetUsingAbsoluteScale(true);
	Art->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	ArtMesh = TSoftObjectPtr<UStaticMesh>(FSoftObjectPath(TEXT("/Game/LastOut/Meshes/SM_LO_CameraHead.SM_LO_CameraHead")));
	Beam = CreateDefaultSubobject<USpotLightComponent>(TEXT("Beam"));
	Beam->SetupAttachment(Head);
	Beam->SetUsingAbsoluteScale(true);
	Beam->SetRelativeLocation(FVector(60.f, 0, 0));
	Beam->IntensityUnits = ELightUnits::Candelas;
	Beam->SetIntensity(60.f);
	Beam->SetLightColor(FLinearColor(1.f, 0.15f, 0.1f));
	Beam->SetOuterConeAngle(22.f);
	Beam->SetAttenuationRadius(1700.f);
	Beam->SetCastShadows(false);
}

void ALOSecurityCamera::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	if (UStaticMesh* Model = IsRunningDedicatedServer() ? nullptr : ArtMesh.LoadSynchronous())
	{
		Art->SetStaticMesh(Model);
		Head->SetVisibility(false);
	}
}

void ALOSecurityCamera::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ALOSecurityCamera, bBroken);
}

void ALOSecurityCamera::BeginPlay()
{
	Super::BeginPlay();
	OnRep_Broken();
}

void ALOSecurityCamera::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const AGameStateBase* GameState = GetWorld()->GetGameState();
	if (bBroken || !GameState)
	{
		return;
	}
	// Server time, so everyone sees it point the same way.
	const double Time = GameState->GetServerWorldTimeSeconds() + FMath::Fmod(GetActorLocation().X, 10.0);
	Head->SetWorldRotation(FRotator(-18.0, GetActorRotation().Yaw + FMath::Sin(Time * 0.7) * SweepDegrees, 0.0));
	if (HasAuthority() && GetWorld()->GetTimeSeconds() >= NextScan)
	{
		NextScan = GetWorld()->GetTimeSeconds() + 0.4;
		Scan();
	}
	else if (!HasAuthority())
	{
		if (Beam) Beam->SetVisibility(!ALOAlarmPanel::IsCutAt(GetWorld(), GetActorLocation()));
	}
}

void ALOSecurityCamera::Scan()
{
	if (ALOAlarmPanel::IsCutAt(GetWorld(), GetActorLocation()))
	{
		return;
	}
	const FVector Eye = Head->GetComponentLocation();
	const double Now = GetWorld()->GetTimeSeconds();
	for (TActorIterator<ALOCharacter> It(GetWorld()); It; ++It)
	{
		ALOPlayerState* PS = It->GetPlayerState<ALOPlayerState>();
		const FVector Delta = It->GetActorLocation() - Eye;
		if (!PS || !PS->bMaskOn || It->IsDead() || Delta.Size() > Range || FVector::DotProduct(Delta.GetSafeNormal2D(), Head->GetForwardVector().GetSafeNormal2D()) < 0.9)
		{
			continue;
		}
		if (const double* Last = LastReports.Find(PS); Last && Now - *Last < 20.0)
		{
			continue;
		}
		FHitResult Hit;
		if (!GetWorld()->LineTraceSingleByObjectType(Hit, Eye, It->GetActorLocation(), FCollisionObjectQueryParams(ECC_WorldStatic), FCollisionQueryParams(SCENE_QUERY_STAT(LOCamera), false, this)))
		{
			LastReports.Add(PS, Now);
			GetWorld()->GetAuthGameMode<ALOGameMode>()->ReportSighting(PS, It->GetActorLocation());
		}
	}
}

void ALOSecurityCamera::Smash(ALOPlayerState* By)
{
	if (bBroken || !By || By->PlayerRole != ELOPlayerRole::Raider)
	{
		return;
	}
	bBroken = true;
	OnRep_Broken();
	ForceNetUpdate();
	GetWorld()->GetAuthGameMode<ALOGameMode>()->AddHeat(By, 0.5f);
	GetWorldTimerManager().SetTimer(RepairTimer, FTimerDelegate::CreateWeakLambda(this, [this]()
	{
		bBroken = false;
		OnRep_Broken();
		ForceNetUpdate();
	}), FMath::Max(1.f, ULOGameSettings::Get().CameraRepairSeconds), false);
}

void ALOSecurityCamera::OnRep_Broken()
{
	if (Beam) Beam->SetVisibility(!bBroken);
	if (bBroken)
	{
		Head->SetRelativeRotation(FRotator(-65.0, 20.0, 12.0));
	}
}

// ---------------------------------------------------------------- Fence

ALOFence::ALOFence()
{
	SetArtName(TEXT("SM_LO_FenceTable"));
	Sign->SetText(LOCTEXT("SignFence", "CASH  NO NAMES"));
	StatusLight->SetLightColor(FLinearColor(1.f, 0.4f, 0.1f));
}

FText ALOFence::GetInteractPrompt(const ALOCharacter* User) const { return LOCTEXT("UseFence", "Deal with the fence"); }

bool ALOFence::CanInteract(const ALOCharacter* User, FText& OutReason) const
{
	const ALOPlayerState* PS = User ? User->GetPlayerState<ALOPlayerState>() : nullptr;
	OutReason = LOCTEXT("FenceMask", "No mask, no deal.");
	return PS && PS->PlayerRole == ELOPlayerRole::Raider && PS->bMaskOn;
}

void ALOFence::OnInteractCompleted(ALOCharacter* User)
{
	if (ALOPlayerController* PC = User->GetController<ALOPlayerController>())
	{
		PC->ClientOpenPage(uint8(ELOMenuPage::Fence));
	}
}

#undef LOCTEXT_NAMESPACE
