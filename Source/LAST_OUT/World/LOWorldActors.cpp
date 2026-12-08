#include "World/LOWorldActors.h"

#include "Components/AudioComponent.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Components/BoxComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "EngineUtils.h"
#include "GameFramework/GameStateBase.h"
#include "Sound/SoundBase.h"
#include "Game/LOGameMode.h"
#include "Net/UnrealNetwork.h"
#include "Player/LOCharacter.h"
#include "Player/LOPlayerController.h"
#include "Player/LOPlayerState.h"
#include "TimerManager.h"
#include "Engine/StaticMesh.h"
#include "Player/LOBody.h"
#include "UObject/ConstructorHelpers.h"
#include "World/LOSecurity.h"

#define LOCTEXT_NAMESPACE "LastOut"

/** Random restocks, picked-clean spots and thinner repeat raids. Scripted tests run without them (their timings
 *  assume a fixed restock) unless -LOAntiFarm asks for them. */
static bool AntiFarmOn()
{
#if !UE_BUILD_SHIPPING
	static const bool bOff = FParse::Param(FCommandLine::Get(), TEXT("LOTestHooks")) && !FParse::Param(FCommandLine::Get(), TEXT("LOAntiFarm"));
	return !bOff;
#else
	return true;
#endif
}

static const ALOPlayerState* GetState(const ALOCharacter* User)
{
	return User ? User->GetPlayerState<ALOPlayerState>() : nullptr;
}

// ---------------------------------------------------------------- Zone

ALOZoneVolume::ALOZoneVolume()
{
	Box = CreateDefaultSubobject<UBoxComponent>(TEXT("Box"));
	Box->SetBoxExtent(FVector(1000.f));
	Box->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	RootComponent = Box;
}

FName ALOZoneVolume::GetZoneAt(const UWorld* World, const FVector& Location)
{
	const ALOZoneVolume* Best = nullptr;
	for (TActorIterator<ALOZoneVolume> It(World); It; ++It)
	{
		const FVector Local = It->Box->GetComponentTransform().InverseTransformPosition(Location);
		const FVector Extent = It->Box->GetUnscaledBoxExtent();
		const bool bInside = FMath::Abs(Local.X) <= Extent.X && FMath::Abs(Local.Y) <= Extent.Y && FMath::Abs(Local.Z) <= Extent.Z;
		if (bInside && (!Best || It->Priority > Best->Priority))
		{
			Best = *It;
		}
	}
	return Best ? Best->ZoneId : NAME_None;
}

// ---------------------------------------------------------------- Base

ALOInteractableActor::ALOInteractableActor()
{
	bReplicates = true;
	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	RootComponent = Mesh;
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
	Mesh->SetStaticMesh(Cube.Object);

	Sign = CreateDefaultSubobject<UTextRenderComponent>(TEXT("Sign"));
	Sign->SetupAttachment(Mesh);
	Sign->SetUsingAbsoluteScale(true);
	Sign->SetRelativeLocation(FVector(0, 0, 90.f));
	Sign->SetHorizontalAlignment(EHTA_Center);
	Sign->SetWorldSize(32.f);

	StatusLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("StatusLight"));
	StatusLight->SetupAttachment(Mesh);
	StatusLight->SetRelativeLocation(FVector(0, 0, 130.f));
	StatusLight->IntensityUnits = ELightUnits::Candelas;
	StatusLight->SetIntensity(12.f);
	StatusLight->SetAttenuationRadius(700.f);
	StatusLight->SetCastShadows(false);

	Art = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Art"));
	Art->SetupAttachment(Mesh);
	Art->SetUsingAbsoluteScale(true);
	Art->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Dressing = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Dressing"));
	Dressing->SetupAttachment(Art);
	Dressing->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Dressing->SetCanEverAffectNavigation(false);
}

void ALOInteractableActor::SetArtName(const TCHAR* Name)
{
	ArtMesh = TSoftObjectPtr<UStaticMesh>(FSoftObjectPath(FString::Printf(TEXT("/Game/LastOut/Meshes/%s.%s"), Name, Name)));
}

void ALOInteractableActor::SetDressing(const TCHAR* Name, const FTransform& At)
{
	DressingMesh = TSoftObjectPtr<UStaticMesh>(FSoftObjectPath(FString::Printf(TEXT("/Game/LastOut/Meshes/%s.%s"), Name, Name)));
	Dressing->SetRelativeTransform(At);
}

FText ALOInteractableActor::GetInteractTitle() const
{
	return Sign ? Sign->Text : FText::GetEmpty();
}

void ALOInteractableActor::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	ApplyArt();
}

void ALOInteractableActor::ApplyArt()
{
	if (UStaticMesh* Extra = IsRunningDedicatedServer() || DressingMesh.IsNull() ? nullptr : DressingMesh.LoadSynchronous(); Extra && Dressing->GetStaticMesh() != Extra)
	{
		Dressing->SetStaticMesh(Extra);
	}
	UStaticMesh* Model = IsRunningDedicatedServer() || ArtMesh.IsNull() ? nullptr : ArtMesh.LoadSynchronous();
	if (Model && Art->GetStaticMesh() != Model)
	{
		Art->SetStaticMesh(Model);
	}
	if (Model)
	{
		Mesh->SetVisibility(false);
	}
}

// ---------------------------------------------------------------- Supply target

ALOSupplyTarget::ALOSupplyTarget()
{
	bAlwaysRelevant = true;
	SetArtName(TEXT("SM_LO_SupplyCage"));
	Sign->SetText(LOCTEXT("SignSupply", "SUPPLY"));
}

void ALOSupplyTarget::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ALOSupplyTarget, bDepleted);
	DOREPLIFETIME(ALOSupplyTarget, ActiveRaider);
	DOREPLIFETIME(ALOSupplyTarget, Contents);
	DOREPLIFETIME(ALOSupplyTarget, bPickedOver);
}

void ALOSupplyTarget::BeginPlay()
{
	Super::BeginPlay();
	if (bNearbyOnly)
	{
		bAlwaysRelevant = false;
		SetNetCullDistanceSquared(FMath::Square(8000.f));
		StatusLight->SetVisibility(false);
	}
	OnRep_State();
}

void ALOSupplyTarget::OnRep_State()
{
	const FLinearColor Color = bDepleted ? FLinearColor(0.08f, 0.08f, 0.08f) : ActiveRaider ? FLinearColor(1.f, 0.08f, 0.03f) : FLinearColor(1.f, 0.6f, 0.1f);
	StatusLight->SetLightColor(Color);
	StatusLight->SetIntensity(bDepleted ? 0.f : StatusBrightness);
}

FText ALOSupplyTarget::GetInteractTitle() const
{
	// Its own name, even where the floating sign is blank (indoors) or generic.
	const FLOObjectiveRow* Row = ULOGameSettings::FindObjective(ObjectiveId);
	return Row ? Row->DisplayName : FText::FromName(ObjectiveId);
}

FText ALOSupplyTarget::GetInteractPrompt(const ALOCharacter* User) const
{
	// The prompt header names the spot (GetInteractTitle); the option row says only what to do, as in the reference.
	if (IsSearch())
	{
		return LOCTEXT("SupplySearch", "Search");
	}
	if (bDepleted)
	{
		return bPickedOver ? LOCTEXT("SupplyPicked", "Picked clean") : LOCTEXT("SupplyEmpty", "Emptied");
	}
	return bNeedsDrill ? LOCTEXT("SupplyDrill", "Place drill") : !RequiredKey.IsNone() ? LOCTEXT("SupplyKey", "Use key") : LOCTEXT("SupplyRaid", "Raid");
}

bool ALOSupplyTarget::CanInteract(const ALOCharacter* User, FText& OutReason) const
{
	const ALOPlayerState* PS = GetState(User);
	if (!PS || PS->PlayerRole != ELOPlayerRole::Raider || !PS->bMaskOn)
	{
		OutReason = LOCTEXT("NeedMask", "Put on a mask to raid.");
		return false;
	}
	if (IsSearch())
	{
		// What the raid turned up and nobody took yet: no key, drill or vault needed to look again.
		return true;
	}
	if (LockedBy && !LockedBy->bDepleted)
	{
		OutReason = LOCTEXT("VaultShut", "The vault is shut. Drill the door first.");
		return false;
	}
	if (bDepleted)
	{
		OutReason = bPickedOver ? LOCTEXT("PickedOver", "Someone picked this clean. Try elsewhere.") : LOCTEXT("Emptied", "Already emptied.");
		return false;
	}
	if (!RequiredKey.IsNone() && PS->Inventory.Count(RequiredKey) <= 0)
	{
		const FLOItemRow* Key = ULOGameSettings::FindItem(RequiredKey);
		OutReason = FText::Format(LOCTEXT("NeedKey", "Locked. Needs a {0}."), Key ? Key->DisplayName : FText::FromName(RequiredKey));
		return false;
	}
	if (bNeedsDrill && PS->Inventory.Count(TEXT("Drill")) <= 0)
	{
		OutReason = LOCTEXT("NeedDrill", "A safe. Bring a Yard Drill.");
		return false;
	}
	if (ActiveRaider && ActiveRaider != User)
	{
		OutReason = LOCTEXT("Busy", "Someone else is raiding this.");
		return false;
	}
	return true;
}

bool ALOSupplyTarget::IsSearch() const
{
	return bDepleted && !Contents.Items.IsEmpty() && !IsA<ALOVaultDoor>();
}

float ALOSupplyTarget::GetInteractSeconds() const
{
	if (IsSearch())
	{
		return 0.3f;
	}
	const FLOObjectiveRow* Row = ULOGameSettings::FindObjective(ObjectiveId);
	return Row ? FMath::Max(0.1f, Row->RaidSeconds) : 6.f;
}

float ALOSupplyTarget::GetInteractSecondsFor(const ALOCharacter* User) const
{
	const ALOPlayerState* PS = GetState(User);
	return GetInteractSeconds() * (PS && PS->Inventory.Count(TEXT("Drill")) > 0 ? 0.5f : 1.f);
}

void ALOSupplyTarget::OnInteractStarted(ALOCharacter* User)
{
	if (IsSearch())
	{
		return;
	}
	ActiveRaider = User;
	OnRep_State();
	ForceNetUpdate();
	const FLOObjectiveRow* Row = ULOGameSettings::FindObjective(ObjectiveId);
	const bool bSilent = ALOAlarmPanel::IsCutAt(GetWorld(), GetActorLocation());
	ALOGameMode* GameMode = GetWorld()->GetAuthGameMode<ALOGameMode>();
	GameMode->BeginIncident(User->GetPlayerState<ALOPlayerState>(), Row ? Row->DisplayName : FText::GetEmpty(), GetActorLocation(), bSilent);
	// The building's bell. Vault doors ring the whole city from VaultAlarm instead, once the drill is on.
	if (!bSilent && !IsA<ALOVaultDoor>())
	{
		GameMode->SoundAlarm(this, Row ? Row->DisplayName : FText::GetEmpty(), GetActorLocation(), bServerAlarm, bServerAlarm ? 120.f : 45.f);
	}
}

void ALOSupplyTarget::OnInteractCancelled(ALOCharacter* User)
{
	if (IsSearch())
	{
		return;
	}
	ActiveRaider = nullptr;
	OnRep_State();
	ForceNetUpdate();
	if (ALOGameMode* GameMode = GetWorld()->GetAuthGameMode<ALOGameMode>())
	{
		GameMode->ScheduleIncidentEnd(User->GetPlayerState<ALOPlayerState>());
	}
}

void ALOSupplyTarget::OnInteractCompleted(ALOCharacter* User)
{
	if (IsSearch())
	{
		if (ALOPlayerController* PC = Cast<ALOPlayerController>(User->GetController()))
		{
			PC->ClientOpenLoot(this);
		}
		return;
	}
	ActiveRaider = nullptr;
	bDepleted = true;
	OnRep_State();
	ForceNetUpdate();
	const FLOObjectiveRow* Row = ULOGameSettings::FindObjective(ObjectiveId);
	GetWorldTimerManager().SetTimer(RestockTimer, this, &ALOSupplyTarget::Restock, RestockDelay(180.f), false);
	ALOGameMode* GameMode = GetWorld()->GetAuthGameMode<ALOGameMode>();
	// The same raider back at the same spot soon gets half the picks (pool rows only), so camping one shelf pays less.
	float PickScale = 1.f;
	if (const APlayerState* Raider = User->GetPlayerState(); Raider && Row && Row->RepeatSeconds > 0.f && AntiFarmOn())
	{
		const double Now = GetWorld()->GetTimeSeconds();
		if (const double* Last = LastRaidBy.Find(Raider->GetPlayerId()); Last && Now - *Last < Row->RepeatSeconds)
		{
			PickScale = 0.5f;
		}
		LastRaidBy.Add(Raider->GetPlayerId(), Now);
	}
	if (!RequiredKey.IsNone())
	{
		// The key goes into the lock and stays there.
		FString Error;
		const FName Key = RequiredKey;
		User->GetPlayerState<ALOPlayerState>()->Commit([Key](FLOProfile&, FLOInventoryData& Inventory) { return Inventory.Consume(Key, 1); }, Error);
	}
	// The haul goes into this spot's own grid; the Loot page opens so the raider picks what to carry.
	GameMode->GrantRaidLoot(User->GetPlayerState<ALOPlayerState>(), ObjectiveId, GetActorLocation(), Contents, PickScale);
	ForceNetUpdate();
	if (ALOPlayerController* PC = Cast<ALOPlayerController>(User->GetController()); PC && !Contents.Items.IsEmpty())
	{
		PC->ClientOpenLoot(this);
	}
	GameMode->AddFeat(User->GetPlayerState<ALOPlayerState>(), LOBoard::Raids);
	if (bNeedsDrill)
	{
		GameMode->AddFeat(User->GetPlayerState<ALOPlayerState>(), LOBoard::Drills);
	}
	GameMode->ScheduleIncidentEnd(User->GetPlayerState<ALOPlayerState>());
}

float ALOSupplyTarget::RestockDelay(float Fallback) const
{
	const FLOObjectiveRow* Row = ULOGameSettings::FindObjective(ObjectiveId);
	const float Base = Row ? FMath::Max(1.f, Row->RestockSeconds) : Fallback;
	return Row && Row->bRandomRestock && AntiFarmOn() ? Base * FMath::FRandRange(0.75f, 1.5f) : Base;
}

void ALOSupplyTarget::Restock()
{
	Contents.Items.Reset();
	const FLOObjectiveRow* Row = ULOGameSettings::FindObjective(ObjectiveId);
	bPickedOver = Row && !IsA<ALOVaultDoor>() && AntiFarmOn() && FMath::FRand() < Row->PickedOverChance;
	if (bPickedOver)
	{
		// Someone beat everyone to it: stays empty until the next restock rolls again.
		GetWorldTimerManager().SetTimer(RestockTimer, this, &ALOSupplyTarget::Restock, RestockDelay(180.f), false);
	}
	else
	{
		bDepleted = false;
	}
	OnRep_State();
	ForceNetUpdate();
}

// ---------------------------------------------------------------- Vault door

ALOVaultDoor::ALOVaultDoor()
{
	PrimaryActorTick.bCanEverTick = true;
	SetArtName(TEXT("SM_LO_VaultDoor"));
	Mesh->SetRelativeScale3D(FVector(0.3f, 1.7f, 2.5f));
	Sign->SetText(FText::GetEmpty());
	StatusLight->SetRelativeLocation(FVector(250.f, 0, 40.f));
	DrillArt = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("DrillArt"));
	DrillArt->SetupAttachment(Mesh);
	DrillArt->SetUsingAbsoluteScale(true);
	DrillArt->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	DrillArt->SetVisibility(false);
}

void ALOVaultDoor::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ALOVaultDoor, DrillEndTime);
}

void ALOVaultDoor::BeginPlay()
{
	Super::BeginPlay();
	if (UsesPlacedDrill() && GetNetMode() != NM_DedicatedServer)
	{
		DrillArt->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Game/LastOut/Meshes/SM_LO_VaultDrill.SM_LO_VaultDrill")));
		// Clamped to the wheel, off to the side away from the hinge.
		DrillArt->SetWorldLocationAndRotation(GetActorLocation() + GetActorQuat().RotateVector(FVector(24.f, 30.f, -35.f)), GetActorRotation());
	}
	OnRep_State();
}

float ALOVaultDoor::DrillSecondsLeft() const
{
	const AGameStateBase* GameState = GetWorld() ? GetWorld()->GetGameState() : nullptr;
	return IsDrilling() && GameState ? FMath::Max(0.f, float(DrillEndTime - GameState->GetServerWorldTimeSeconds())) : 0.f;
}

void ALOVaultDoor::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (GetNetMode() == NM_DedicatedServer)
	{
		return;
	}
	if (IsDrilling())
	{
		// The alarm beacon over the door flashes while the drill bites.
		const float Pulse = 0.5f + 0.5f * FMath::Sin(GetWorld()->GetTimeSeconds() * 9.f);
		StatusLight->SetLightColor(FLinearColor(1.f, 0.05f, 0.02f));
		StatusLight->SetIntensity(FMath::Max(StatusBrightness, 4.f) * (0.2f + 1.8f * Pulse));
	}
	const float Wanted = bDepleted ? 105.f : 0.f;
	if (Angle == Wanted)
	{
		return;
	}
	Angle = FMath::FInterpConstantTo(Angle, Wanted, DeltaSeconds, 45.f);
	// The hinge is on the edge, the model pivots in its middle.
	const FQuat Base = GetActorQuat();
	const FVector Hinge = GetActorLocation() + Base.RotateVector(FVector(0, -85.f, 0));
	const FQuat Turned = Base * FQuat(FVector::UpVector, FMath::DegreesToRadians(-Angle));
	Art->SetWorldLocationAndRotation(Hinge + Turned.RotateVector(FVector(0, 85.f, 0)), Turned);
}

void ALOVaultDoor::OnRep_State()
{
	Super::OnRep_State();
	Mesh->SetCollisionEnabled(bDepleted ? ECollisionEnabled::NoCollision : ECollisionEnabled::QueryAndPhysics);
	if (DrillArt)
	{
		DrillArt->SetVisibility(IsDrilling());
	}
	UpdateDrillSound();
}

void ALOVaultDoor::UpdateDrillSound()
{
	if (GetNetMode() == NM_DedicatedServer || !GetWorld() || !HasActorBegunPlay())
	{
		return;
	}
	auto Start = [this](const TCHAR* Path, float Reach, float Volume) -> UAudioComponent*
	{
		USoundBase* Sound = LoadObject<USoundBase>(nullptr, Path);
		if (!Sound)
		{
			return nullptr;
		}
		UAudioComponent* Audio = NewObject<UAudioComponent>(this);
		Audio->SetSound(Sound);
		Audio->bAutoDestroy = false;
		Audio->bOverrideAttenuation = true;
		Audio->AttenuationOverrides.bAttenuate = true;
		Audio->AttenuationOverrides.FalloffDistance = Reach;
		Audio->AttenuationOverrides.AttenuationShapeExtents = FVector(Reach * 0.08f, 0, 0);
		Audio->AttenuationOverrides.DistanceAlgorithm = EAttenuationDistanceModel::NaturalSound;
		Audio->SetVolumeMultiplier(Volume);
		Audio->SetupAttachment(DrillArt);
		Audio->RegisterComponent();
		Audio->Play();
		return Audio;
	};
	if (IsDrilling() && !DrillSound)
	{
		DrillSound = Start(TEXT("/Game/LastOut/Audio/S_LO_Drill.S_LO_Drill"), 2600.f, 0.9f);
		// The bell is heard across the city.
		AlarmSound = Start(TEXT("/Game/LastOut/Audio/S_LO_Alarm.S_LO_Alarm"), 14000.f, 0.7f);
	}
	else if (!IsDrilling())
	{
		for (TObjectPtr<UAudioComponent>* Audio : { &DrillSound, &AlarmSound })
		{
			if (*Audio)
			{
				(*Audio)->Stop();
				(*Audio)->DestroyComponent();
				*Audio = nullptr;
			}
		}
	}
}

FText ALOVaultDoor::GetInteractPrompt(const ALOCharacter* User) const
{
	if (bDepleted)
	{
		return LOCTEXT("VaultOpen", "The vault is open");
	}
	if (IsDrilling())
	{
		const ALOPlayerState* PS = GetState(User);
		return PS && PS->PlayerRole == ELOPlayerRole::Bluefor ? LOCTEXT("VaultPull", "Take the drill off the vault door")
			: FText::Format(LOCTEXT("VaultRunning", "Drill running: {0}s"), FText::AsNumber(FMath::CeilToInt(DrillSecondsLeft())));
	}
	return LOCTEXT("VaultDrill", "Place the drill on the vault door");
}

bool ALOVaultDoor::CanInteract(const ALOCharacter* User, FText& OutReason) const
{
	if (!UsesPlacedDrill())
	{
		return Super::CanInteract(User, OutReason);
	}
	const ALOPlayerState* PS = GetState(User);
	if (IsDrilling())
	{
		if (PS && PS->PlayerRole == ELOPlayerRole::Bluefor)
		{
			return true;
		}
		OutReason = FText::Format(LOCTEXT("VaultBusy", "The drill is running. {0}s to go."), FText::AsNumber(FMath::CeilToInt(DrillSecondsLeft())));
		return false;
	}
	if (!Super::CanInteract(User, OutReason))
	{
		return false;
	}
	if (PS->Inventory.Count(TEXT("Drill")) <= 0)
	{
		OutReason = LOCTEXT("VaultNeedDrill", "A vault door. Bring a Yard Drill.");
		return false;
	}
	return true;
}

float ALOVaultDoor::GetInteractSecondsFor(const ALOCharacter* User) const
{
	if (!UsesPlacedDrill())
	{
		return Super::GetInteractSecondsFor(User);
	}
	const ALOPlayerState* PS = GetState(User);
	return PS && PS->PlayerRole == ELOPlayerRole::Bluefor ? 4.f : 3.f;
}

void ALOVaultDoor::OnInteractStarted(ALOCharacter* User)
{
	// An officer taking the drill off is not a raid.
	if (!UsesPlacedDrill() || !IsDrilling())
	{
		Super::OnInteractStarted(User);
	}
}

void ALOVaultDoor::OnInteractCancelled(ALOCharacter* User)
{
	if (!UsesPlacedDrill() || !IsDrilling())
	{
		Super::OnInteractCancelled(User);
	}
}

void ALOVaultDoor::OnInteractCompleted(ALOCharacter* User)
{
	ALOGameMode* GameMode = GetWorld()->GetAuthGameMode<ALOGameMode>();
	ALOPlayerState* PS = User->GetPlayerState<ALOPlayerState>();
	if (!UsesPlacedDrill())
	{
		ActiveRaider = nullptr;
		OpenDoor(PS);
		return;
	}
	if (IsDrilling())
	{
		if (!PS || PS->PlayerRole != ELOPlayerRole::Bluefor)
		{
			return;
		}
		DrillEndTime = 0.0;
		GetWorldTimerManager().ClearTimer(DrillTimer);
		OnRep_State();
		ForceNetUpdate();
		GameMode->VaultDrillPulled(this, PS, DrillOwner.Get());
		DrillOwner.Reset();
		return;
	}
	ActiveRaider = nullptr;
	const FLOObjectiveRow* Row = ULOGameSettings::FindObjective(ObjectiveId);
	const float Seconds = Row ? FMath::Max(1.f, Row->RaidSeconds) : 60.f;
	DrillEndTime = GetWorld()->GetGameState()->GetServerWorldTimeSeconds() + Seconds;
	DrillOwner = PS;
	GetWorldTimerManager().SetTimer(DrillTimer, this, &ALOVaultDoor::FinishDrill, Seconds, false);
	OnRep_State();
	ForceNetUpdate();
	GameMode->VaultAlarm(this, PS, Row ? Row->DisplayName : FText::FromName(ObjectiveId));
}

void ALOVaultDoor::FinishDrill()
{
	DrillEndTime = 0.0;
	OpenDoor(DrillOwner.Get());
	DrillOwner.Reset();
}

void ALOVaultDoor::OpenDoor(ALOPlayerState* PS)
{
	bDepleted = true;
	OnRep_State();
	ForceNetUpdate();
	const FLOObjectiveRow* Row = ULOGameSettings::FindObjective(ObjectiveId);
	GetWorldTimerManager().SetTimer(RestockTimer, this, &ALOVaultDoor::Restock, Row ? FMath::Max(1.f, Row->RestockSeconds) : 300.f, false);
	if (PS)
	{
		ALOGameMode* GameMode = GetWorld()->GetAuthGameMode<ALOGameMode>();
		GameMode->AddHeat(PS, 1.f);
		GameMode->ScheduleIncidentEnd(PS);
		GameMode->AddFeat(PS, LOBoard::Drills);
	}
	UE_LOG(LogLastOut, Log, TEXT("VAULT opened by %s"), PS ? *PS->GetPlayerName() : TEXT("(gone)"));
}

void ALOVaultDoor::Restock()
{
	for (TActorIterator<ALOCharacter> It(GetWorld()); It; ++It)
	{
		if (FVector::Dist(It->GetActorLocation(), GetActorLocation()) < ClearRadius)
		{
			GetWorldTimerManager().SetTimer(RestockTimer, this, &ALOVaultDoor::Restock, 10.f, false);
			return;
		}
	}
	Super::Restock();
}

// ---------------------------------------------------------------- Key room door

ALOKeyDoor::ALOKeyDoor()
{
	SetArtName(TEXT("SM_LO_KeyDoorGreen"));
	Mesh->SetRelativeScale3D(FVector(0.2f, 1.7f, 2.5f));
	RequiredKey = TEXT("KeyGreen");
	ClearRadius = 520.f;
}

FText ALOKeyDoor::GetInteractPrompt(const ALOCharacter* User) const
{
	if (bDepleted)
	{
		return LOCTEXT("KeyDoorOpen", "The key room is open");
	}
	const FLOItemRow* Key = ULOGameSettings::FindItem(RequiredKey);
	return FText::Format(LOCTEXT("KeyDoorUse", "Unlock with the {0}"), Key ? Key->DisplayName : FText::FromName(RequiredKey));
}

void ALOKeyDoor::OnInteractCompleted(ALOCharacter* User)
{
	ActiveRaider = nullptr;
	bDepleted = true;
	OnRep_State();
	ForceNetUpdate();
	const FLOObjectiveRow* Row = ULOGameSettings::FindObjective(ObjectiveId);
	GetWorldTimerManager().SetTimer(RestockTimer, this, &ALOKeyDoor::Restock, Row ? FMath::Max(1.f, Row->RestockSeconds) : 600.f, false);
	ALOGameMode* GameMode = GetWorld()->GetAuthGameMode<ALOGameMode>();
	ALOPlayerState* PS = User->GetPlayerState<ALOPlayerState>();
	// The key goes into the lock and stays there.
	FString Error;
	const FName Key = RequiredKey;
	PS->Commit([Key](FLOProfile&, FLOInventoryData& Inventory) { return Inventory.Consume(Key, 1); }, Error);
	GameMode->AddHeat(PS, Key == TEXT("KeyGold") ? 1.f : 0.5f);
	GameMode->ScheduleIncidentEnd(PS);
	GameMode->AddFeat(PS, LOBoard::KeyRooms);
	if (Key == TEXT("KeyGold"))
	{
		GameMode->AddFeat(PS, LOBoard::GoldRooms);
	}
	UE_LOG(LogLastOut, Log, TEXT("KEYROOM %s opened by %s with %s"), *GetName(), *PS->GetPlayerName(), *Key.ToString());
}

// ---------------------------------------------------------------- Ground container

ALOLootContainer::ALOLootContainer()
{
	SetArtName(TEXT("SM_LO_LootBag"));
	Mesh->SetRelativeScale3D(FVector(0.7f, 0.5f, 0.35f));
	Mesh->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
	Sign->SetText(LOCTEXT("SignDropped", "DROPPED"));
	StatusLight->SetLightColor(FLinearColor(1.f, 0.15f, 0.05f));
}

void ALOLootContainer::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ALOLootContainer, Contents);
	DOREPLIFETIME(ALOLootContainer, Dropper);
}

void ALOLootContainer::AddItems(TArray<FLOItemInstance>&& InItems)
{
	for (FLOItemInstance& Item : InItems)
	{
		ALOGameMode::AddGrowing(Contents, MoveTemp(Item));
	}
	ForceNetUpdate();
}

TArray<FLOItemInstance> ALOLootContainer::TakeAll()
{
	TArray<FLOItemInstance> Out = MoveTemp(Contents.Items);
	Contents.Items.Reset();
	ForceNetUpdate();
	return Out;
}

FText ALOLootContainer::GetInteractPrompt(const ALOCharacter* User) const
{
	return FText::Format(LOCTEXT("Recover", "Open ({0})"), FText::AsNumber(Num()));
}

bool ALOLootContainer::CanInteract(const ALOCharacter* User, FText& OutReason) const
{
	const ALOPlayerState* PS = GetState(User);
	if (!ALOGameMode::CanLootFrom(PS, this))
	{
		OutReason = LOCTEXT("SettlerNoLoot", "Protected Settlers cannot take unsecured goods.");
		return false;
	}
	return Num() > 0;
}

void ALOLootContainer::OnInteractCompleted(ALOCharacter* User)
{
	if (ALOPlayerController* PC = Cast<ALOPlayerController>(User->GetController()))
	{
		PC->ClientOpenLoot(this);
	}
}

// ---------------------------------------------------------------- Extraction

ALOExtractionPoint::ALOExtractionPoint()
{
	bAlwaysRelevant = true;
	SetArtName(TEXT("SM_LO_Beacon"));
	Sign->SetText(LOCTEXT("SignExtract", "EXTRACTION"));
	StatusLight->SetLightColor(FLinearColor(0.1f, 1.f, 0.3f));
}

FText ALOExtractionPoint::GetInteractPrompt(const ALOCharacter* User) const
{
	return LOCTEXT("Extract", "Extract with your haul");
}

bool ALOExtractionPoint::CanInteract(const ALOCharacter* User, FText& OutReason) const
{
	const ALOPlayerState* PS = GetState(User);
	if (!PS || PS->PlayerRole != ELOPlayerRole::Raider || PS->bExtracted)
	{
		OutReason = LOCTEXT("RaidersOnly", "Only Raiders extract here.");
		return false;
	}
	return true;
}

void ALOExtractionPoint::OnInteractCompleted(ALOCharacter* User)
{
	if (ALOPlayerController* PC = User->GetController<ALOPlayerController>())
	{
		GetWorld()->GetAuthGameMode<ALOGameMode>()->CompleteExtraction(PC);
	}
}

// ---------------------------------------------------------------- Duty terminal

ALODutyTerminal::ALODutyTerminal()
{
	SetArtName(TEXT("SM_LO_KioskBlue"));
	Sign->SetText(LOCTEXT("SignDuty", "BLUEFOR DUTY"));
	StatusLight->SetLightColor(FLinearColor(0.1f, 0.35f, 1.f));
}

FText ALODutyTerminal::GetInteractPrompt(const ALOCharacter* User) const
{
	const ALOPlayerState* PS = GetState(User);
	if (PS && PS->PlayerRole == ELOPlayerRole::Bluefor)
	{
		return PS->Inventory.CountContested() > 0 ? LOCTEXT("HandIn", "Hand in evidence") : LOCTEXT("GoOff", "End shift and collect salary");
	}
	if (PS && PS->HasSalary())
	{
		return LOCTEXT("Collect", "Collect your salary");
	}
	return LOCTEXT("GoOn", "Go on duty as BLUEFOR");
}

bool ALODutyTerminal::CanInteract(const ALOCharacter* User, FText& OutReason) const
{
	const ALOPlayerState* PS = GetState(User);
	if (!PS || PS->PlayerRole == ELOPlayerRole::Raider || PS->bIncidentActive)
	{
		OutReason = LOCTEXT("DutyRaider", "Resolve your raid first.");
		return false;
	}
	return true;
}

void ALODutyTerminal::OnInteractCompleted(ALOCharacter* User)
{
	if (ALOPlayerController* PC = User->GetController<ALOPlayerController>())
	{
		GetWorld()->GetAuthGameMode<ALOGameMode>()->UseDutyTerminal(PC);
	}
}

// ---------------------------------------------------------------- Market

ALOMarketTerminal::ALOMarketTerminal()
{
	SetArtName(TEXT("SM_LO_KioskOchre"));
	Sign->SetText(LOCTEXT("SignMarket", "TRADE"));
	StatusLight->SetLightColor(FLinearColor(1.f, 0.85f, 0.5f));
}

FText ALOMarketTerminal::GetInteractPrompt(const ALOCharacter* User) const
{
	return LOCTEXT("Trade", "Sell secured goods");
}

bool ALOMarketTerminal::CanInteract(const ALOCharacter* User, FText& OutReason) const
{
	const ALOPlayerState* PS = GetState(User);
	return PS && PS->CanTrade(OutReason);
}

void ALOMarketTerminal::OnInteractCompleted(ALOCharacter* User)
{
	if (ALOPlayerController* PC = User->GetController<ALOPlayerController>())
	{
		PC->ClientOpenMarket();
	}
}

// ---------------------------------------------------------------- Medical post

ALOMedicalPost::ALOMedicalPost()
{
	SetArtName(TEXT("SM_LO_MedPost"));
	Sign->SetText(LOCTEXT("SignMedical", "MEDIC"));
	StatusLight->SetLightColor(FLinearColor(0.6f, 1.f, 0.85f));
}

FText ALOMedicalPost::GetInteractPrompt(const ALOCharacter* User) const { return LOCTEXT("GetTreated", "Get patched up"); }

bool ALOMedicalPost::CanInteract(const ALOCharacter* User, FText& OutReason) const
{
	const ALOPlayerState* PS = GetState(User);
	if (!PS || PS->bIncidentActive || PS->Inventory.CountContested() > 0)
	{
		OutReason = LOCTEXT("MedicHot", "Not while you are hot.");
		return false;
	}
	OutReason = LOCTEXT("MedicFine", "You are in good shape.");
	return User->Health < User->GetMaxHealth();
}

void ALOMedicalPost::OnInteractCompleted(ALOCharacter* User)
{
	User->Heal(User->GetMaxHealth());
}

// ---------------------------------------------------------------- Black Perch

static void OpenPage(const ALOCharacter* User, ELOMenuPage Page)
{
	if (ALOPlayerController* PC = User->GetController<ALOPlayerController>())
	{
		PC->ClientOpenPage(uint8(Page));
	}
}

static bool NeedsCalmSettler(const ALOCharacter* User, FText& OutReason)
{
	const ALOPlayerState* PS = GetState(User);
	OutReason = LOCTEXT("CalmOnly", "Settlers only. Mask off, off duty, no raid on you.");
	return PS && PS->IsProtectedSettler();
}

ALORook::ALORook()
{
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cylinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	Mesh->SetStaticMesh(Cylinder.Object);
	Mesh->SetRelativeScale3D(FVector(0.6f, 0.6f, 1.4f));
	Person = CreateDefaultSubobject<ULOBodyComponent>(TEXT("Person"));
	Person->SetupAttachment(Mesh);
	Person->SetUsingAbsoluteScale(true);
	Person->SetRelativeLocation(FVector(0, 0, -51.f));
	Sign->SetText(LOCTEXT("SignRook", "ROOK"));
	StatusLight->SetLightColor(FLinearColor(1.f, 0.75f, 0.4f));
}

void ALORook::PostInitializeComponents()
{
	Super::PostInitializeComponents();
	if (GetWorld() && GetWorld()->IsGameWorld() && GetNetMode() != NM_DedicatedServer)
	{
		FLOOutfit Outfit;
		Outfit.Skin = ULOGameSettings::GetSkinColor(2);
		Outfit.Shirt = FLinearColor(0.16f, 0.05f, 0.02f);
		Outfit.Trousers = FLinearColor(0.03f, 0.03f, 0.03f);
		Outfit.Trim = FLinearColor(0.5f, 0.25f, 0.05f);
		Outfit.Mark = 1;
		Outfit.Headwear = TEXT("SM_LO_Cap");
		Outfit.Torso = TEXT("SM_LO_Vest");
		Person->Dress(Outfit);
		Mesh->SetVisibility(Person->GetSkeletalMeshAsset() == nullptr);
	}
}

FText ALORook::GetInteractPrompt(const ALOCharacter* User) const { return LOCTEXT("TalkRook", "Talk to Rook"); }
void ALORook::OnInteractCompleted(ALOCharacter* User) { OpenPage(User, ELOMenuPage::Rook); }

ALOOutfitter::ALOOutfitter()
{
	SetArtName(TEXT("SM_LO_KioskOchre"));
	Sign->SetText(LOCTEXT("SignOutfitter", "OUTFITTER"));
	StatusLight->SetLightColor(FLinearColor(1.f, 0.6f, 0.2f));
}

FText ALOOutfitter::GetInteractPrompt(const ALOCharacter* User) const { return LOCTEXT("UseOutfitter", "Browse gear"); }

bool ALOOutfitter::CanInteract(const ALOCharacter* User, FText& OutReason) const
{
	const ALOPlayerState* PS = GetState(User);
	OutReason = LOCTEXT("OutfitterDuty", "Not on duty. Use your issued gear.");
	return PS && PS->PlayerRole != ELOPlayerRole::Bluefor;
}

void ALOOutfitter::OnInteractCompleted(ALOCharacter* User) { OpenPage(User, ELOMenuPage::Outfitter); }

ALOHoldingCell::ALOHoldingCell()
{
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

ALOLocker::ALOLocker()
{
	SetArtName(TEXT("SM_LO_Locker"));
	Sign->SetText(LOCTEXT("SignLocker", "LOCKER"));
	StatusLight->SetLightColor(FLinearColor(0.3f, 0.8f, 0.9f));
}

FText ALOLocker::GetInteractPrompt(const ALOCharacter* User) const { return LOCTEXT("OpenLocker", "Open your locker"); }
bool ALOLocker::CanInteract(const ALOCharacter* User, FText& OutReason) const { return NeedsCalmSettler(User, OutReason); }
void ALOLocker::OnInteractCompleted(ALOCharacter* User) { OpenPage(User, ELOMenuPage::Locker); }

ALOMoneyTerminal::ALOMoneyTerminal()
{
	SetArtName(TEXT("SM_LO_Atm"));
	Sign->SetText(LOCTEXT("SignAtm", "ATM"));
	StatusLight->SetLightColor(FLinearColor(0.35f, 1.f, 0.55f));
}

void ALOMoneyTerminal::OnConstruction(const FTransform& Transform)
{
	// The bank counter is a teller's desk; ATMs are cash machines.
	SetArtName(bBank ? TEXT("SM_LO_BankCounter") : TEXT("SM_LO_Atm"));
	if (Sign)
	{
		// The bank has its name on the wall; a cash machine labels itself.
		Sign->SetText(bBank ? FText::GetEmpty() : LOCTEXT("SignAtm", "ATM"));
	}
	Super::OnConstruction(Transform);
}

FText ALOMoneyTerminal::GetInteractPrompt(const ALOCharacter* User) const
{
	return bBank ? LOCTEXT("UseBank", "Bank counter") : LOCTEXT("UseAtm", "Use the ATM");
}

bool ALOMoneyTerminal::CanInteract(const ALOCharacter* User, FText& OutReason) const
{
	const ALOPlayerState* PS = GetState(User);
	OutReason = LOCTEXT("MoneyDuty", "Not on duty.");
	return PS && PS->PlayerRole != ELOPlayerRole::Bluefor;
}

void ALOMoneyTerminal::OnInteractCompleted(ALOCharacter* User)
{
	if (ALOPlayerController* PC = User ? User->GetController<ALOPlayerController>() : nullptr)
	{
		GetWorld()->GetAuthGameMode<ALOGameMode>()->OpenMoney(PC, bBank ? ELOMoneyPlace::Bank : ELOMoneyPlace::Atm);
	}
}

ALOBarterDoor::ALOBarterDoor()
{
	SetArtName(TEXT("SM_LO_BarterDoor"));
	Sign->SetText(FText::GetEmpty());
	StatusLight->SetLightColor(FLinearColor(1.f, 0.55f, 0.15f));
}

FText ALOBarterDoor::GetInteractPrompt(const ALOCharacter* User) const { return LOCTEXT("UseBarter", "Knock on the door"); }

bool ALOBarterDoor::CanInteract(const ALOCharacter* User, FText& OutReason) const
{
	const ALOPlayerState* PS = GetState(User);
	OutReason = LOCTEXT("BarterDuty", "Nobody answers a uniform.");
	return PS && PS->PlayerRole != ELOPlayerRole::Bluefor;
}

void ALOBarterDoor::OnInteractCompleted(ALOCharacter* User) { OpenPage(User, ELOMenuPage::Barter); }

ALORouletteTable::ALORouletteTable()
{
	SetArtName(TEXT("SM_LO_RouletteTable"));
	// The wheel is its own mesh sitting in the table's well (Tools/blender/lo_bl_casino.py WHEEL_AT); Tick turns it.
	SetDressing(TEXT("SM_LO_RouletteWheel"), FTransform(FVector(-4.f, -88.f, 31.f)));
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickInterval = 0.f;
	Sign->SetText(FText::GetEmpty());  // the wall sign behind the table says it
	StatusLight->SetLightColor(FLinearColor(1.f, 0.3f, 0.25f));
}

FText ALORouletteTable::GetInteractPrompt(const ALOCharacter* User) const { return LOCTEXT("UseRoulette", "Play roulette"); }

bool ALORouletteTable::CanInteract(const ALOCharacter* User, FText& OutReason) const
{
	const ALOPlayerState* PS = GetState(User);
	OutReason = LOCTEXT("RouletteDuty", "Not on duty.");
	return PS && PS->PlayerRole != ELOPlayerRole::Bluefor;
}

void ALORouletteTable::OnInteractCompleted(ALOCharacter* User)
{
	if (ALOPlayerController* PC = User ? User->GetController<ALOPlayerController>() : nullptr)
	{
		GetWorld()->GetAuthGameMode<ALOGameMode>()->OpenMoney(PC, ELOMoneyPlace::Casino);
	}
	++Spins;
	OnRep_Spins();
}

void ALORouletteTable::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (IsRunningDedicatedServer() || !Dressing->GetStaticMesh())
	{
		return;
	}
	SpinSpeed = FMath::FInterpTo(SpinSpeed, 24.f, DeltaSeconds, 0.35f);
	Dressing->AddLocalRotation(FRotator(0.f, SpinSpeed * DeltaSeconds, 0.f));
}

void ALORouletteTable::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ALORouletteTable, Spins);
}

ALOBlackjackTable::ALOBlackjackTable()
{
	SetArtName(TEXT("SM_LO_BlackjackTable"));
	DressingMesh.Reset();  // chips, cards and the shoe are part of the table model
	PrimaryActorTick.bCanEverTick = false;
	StatusLight->SetLightColor(FLinearColor(0.3f, 1.f, 0.45f));
}

FText ALOBlackjackTable::GetInteractPrompt(const ALOCharacter* User) const { return LOCTEXT("UseBlackjack", "Play blackjack"); }

void ALOBlackjackTable::OnInteractCompleted(ALOCharacter* User)
{
	if (ALOPlayerController* PC = User ? User->GetController<ALOPlayerController>() : nullptr)
	{
		PC->ClientOpenPage(uint8(ELOMenuPage::Blackjack));
	}
}

ALOTravelTerminal::ALOTravelTerminal()
{
	SetArtName(TEXT("SM_LO_KioskTeal"));
	Sign->SetText(LOCTEXT("SignTravel", "TRAVEL"));
	StatusLight->SetLightColor(FLinearColor(0.7f, 0.45f, 1.f));
}

FText ALOTravelTerminal::GetInteractPrompt(const ALOCharacter* User) const { return LOCTEXT("OpenTravel", "Choose where to go"); }
bool ALOTravelTerminal::CanInteract(const ALOCharacter* User, FText& OutReason) const { return NeedsCalmSettler(User, OutReason); }
void ALOTravelTerminal::OnInteractCompleted(ALOCharacter* User) { OpenPage(User, ELOMenuPage::Travel); }

#undef LOCTEXT_NAMESPACE
