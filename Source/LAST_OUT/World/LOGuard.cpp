#include "World/LOGuard.h"

#include "Components/AudioComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/PointLight.h"
#include "Engine/DamageEvents.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Game/LOGameMode.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Net/UnrealNetwork.h"
#include "Player/LOBody.h"
#include "Player/LOCharacter.h"
#include "Player/LOPlayerState.h"
#include "Sound/SoundBase.h"
#include "TimerManager.h"
#include "World/LOVehicle.h"
#include "World/LOWorldActors.h"

ALOGuard::ALOGuard(const FObjectInitializer& Initializer)
	: Super(Initializer.SetDefaultSubobjectClass<ULOBodyComponent>(ACharacter::MeshComponentName))
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	SetReplicatingMovement(true);
	bUseControllerRotationYaw = false;
	AutoPossessAI = EAutoPossessAI::Disabled;
	GetCapsuleComponent()->InitCapsuleSize(36.f, 92.f);
	UCharacterMovementComponent* Move = GetCharacterMovement();
	// No controller: the server moves them directly.
	Move->bRunPhysicsWithNoController = true;
	Move->bOrientRotationToMovement = false;
	Move->MaxWalkSpeed = 150.f;
	GetMesh()->SetRelativeLocationAndRotation(FVector(0, 0, -92.f), FRotator(0, -90.f, 0));
	GetMesh()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Tags.Add(TEXT("Guard"));
}

void ALOGuard::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ALOGuard, Health);
	DOREPLIFETIME(ALOGuard, bDown);
	DOREPLIFETIME(ALOGuard, Target);
}

ULOBodyComponent* ALOGuard::GetBody() const
{
	return Cast<ULOBodyComponent>(GetMesh());
}

void ALOGuard::BeginPlay()
{
	Super::BeginPlay();
#if !UE_BUILD_SHIPPING
	// Scripted tests walk masked through guarded places; they meet guards only when asked.
	if (HasAuthority() && FParse::Param(FCommandLine::Get(), TEXT("LOTestHooks")) && !FParse::Param(FCommandLine::Get(), TEXT("LOGuards")))
	{
		Destroy();
		return;
	}
#endif
	Home = GetActorTransform();
	Beat.Reset();
	Beat.Add(Home.GetLocation());
	for (const FVector& Point : Route)
	{
		Beat.Add(Home.TransformPositionNoScale(Point));
	}
	Health = MaxHealth;
	if (ULOBodyComponent* Body = GetBody(); Body && GetNetMode() != NM_DedicatedServer)
	{
		const uint32 Seed = GetTypeHash(GetName()) ^ GetTypeHash(Home.GetLocation());
		FLOOutfit Outfit;
		Outfit.bFemale = (Seed & 1) != 0;
		Outfit.Look = int32((Seed >> 4) % 997);
		Outfit.Skin = ULOGameSettings::GetSkinColor(int32((Seed >> 3) % ULOGameSettings::SkinCount));
		Outfit.Shirt = FLinearColor(0.06f, 0.07f, 0.05f);
		Outfit.Trousers = FLinearColor(0.03f, 0.035f, 0.03f);
		Outfit.Trim = FLinearColor(0.35f, 0.3f, 0.12f);
		Outfit.Headwear = bMajorPost ? FName(TEXT("SM_LO_Helmet")) : FName(TEXT("SM_LO_Cap"));
		Outfit.Torso = TEXT("SM_LO_VestHeavy");
		Outfit.Weapon = Weapon;
		Body->Dress(Outfit);
	}
}

void ALOGuard::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (GetNetMode() != NM_DedicatedServer)
	{
		TickLook();
	}
	if (!HasAuthority() || bDown)
	{
		return;
	}
	const double Now = GetWorld()->GetTimeSeconds();
	if (Now >= NextScan)
	{
		NextScan = Now + 0.25;
		Scan();
	}
	if (Target)
	{
		Fight(DeltaSeconds);
	}
	else
	{
		Patrol(DeltaSeconds);
	}
}

bool ALOGuard::IsHostile(const ALOCharacter* Who) const
{
	if (!Who || Who->IsDead() || Who->bDetained || Who->IsDown())
	{
		return false;
	}
	ALOPlayerState* PS = Who->GetPlayerState<ALOPlayerState>();
	if (!PS || PS->CellSeconds > 0)
	{
		return false;
	}
	if (const double* Until = Grudges.Find(PS); Until && *Until > GetWorld()->GetTimeSeconds())
	{
		return true;
	}
	return PS->PlayerRole == ELOPlayerRole::Raider && PS->bMaskOn;
}

bool ALOGuard::CanSee(const ALOCharacter* Who) const
{
	FCollisionQueryParams Params(SCENE_QUERY_STAT(LOGuardSight), false, this);
	Params.AddIgnoredActor(Who);
	Params.AddIgnoredActor(Who->Vehicle.Get());
	FCollisionObjectQueryParams Objects(ECC_WorldStatic);
	Objects.AddObjectTypesToQuery(ECC_WorldDynamic);
	FHitResult Hit;
	return !GetWorld()->LineTraceSingleByObjectType(Hit, GetActorLocation() + FVector(0, 0, 64.f), Who->GetActorLocation() + FVector(0, 0, 40.f), Objects, Params);
}

void ALOGuard::Scan()
{
	const double Now = GetWorld()->GetTimeSeconds();
	for (auto It = Grudges.CreateIterator(); It; ++It)
	{
		if (!It.Key().IsValid() || It.Value() < Now)
		{
			It.RemoveCurrent();
		}
	}
	ALOCharacter* Best = nullptr;
	double BestDistance = TNumericLimits<double>::Max();
	for (TActorIterator<ALOCharacter> It(GetWorld()); It; ++It)
	{
		ALOCharacter* Who = *It;
		const double Distance = FVector::Dist(Who->GetActorLocation(), GetActorLocation());
		if (Distance > SightRange || !IsHostile(Who))
		{
			continue;
		}
		// In front of them, close enough to hear, or already in the fight.
		const FVector Toward = (Who->GetActorLocation() - GetActorLocation()).GetSafeNormal2D();
		if (Who != Target && Distance > 500.0 && FVector::DotProduct(Toward, GetActorForwardVector()) < 0.3)
		{
			continue;
		}
		if (Distance < BestDistance && CanSee(Who))
		{
			Best = Who;
			BestDistance = Distance;
		}
	}
	if (Best)
	{
		if (!Target)
		{
			// A moment to react before the first shot.
			NextShot = FMath::Max(NextShot, Now + 0.7);
		}
		Target = Best;
		LastSeen = Now;
		LastSeenAt = Best->GetActorLocation();
		RaiseAlarm(Best->GetPlayerState<ALOPlayerState>());
	}
	else if (Target && (Now - LastSeen > 8.0 || !IsHostile(Target)))
	{
		Target = nullptr;
	}
}

void ALOGuard::Fight(float DeltaSeconds)
{
	const double Now = GetWorld()->GetTimeSeconds();
	const bool bVisible = Now - LastSeen < 0.4;
	const FVector Aim = bVisible ? Target->GetActorLocation() : LastSeenAt;
	TurnTo(Aim, DeltaSeconds);
	const double Distance = FVector::Dist2D(Aim, GetActorLocation());
	const bool bInLeash = FVector::Dist2D(Home.GetLocation(), GetActorLocation()) < Leash;
	if (bVisible)
	{
		if (Distance > 1100.0 && bInLeash)
		{
			WalkTo(Aim, 260.f);
		}
		const FVector Facing = GetActorForwardVector().GetSafeNormal2D();
		if (Now >= NextShot && FVector::DotProduct(Facing, (Aim - GetActorLocation()).GetSafeNormal2D()) > 0.94)
		{
			Shoot();
		}
	}
	else if (Distance > 150.0 && bInLeash)
	{
		// Go and look where they were last seen.
		WalkTo(Aim, 300.f);
	}
}

void ALOGuard::Patrol(float DeltaSeconds)
{
	const double Now = GetWorld()->GetTimeSeconds();
	if (Beat.Num() <= 1)
	{
		if (FVector::Dist2D(Home.GetLocation(), GetActorLocation()) > 60.0)
		{
			WalkTo(Home.GetLocation(), 150.f);
			TurnTo(Home.GetLocation(), DeltaSeconds);
		}
		else
		{
			// Standing post: look slowly left and right.
			const float Yaw = Home.Rotator().Yaw + FMath::Sin(Now * 0.3) * 40.f;
			SetActorRotation(FMath::RInterpTo(GetActorRotation(), FRotator(0, Yaw, 0), DeltaSeconds, 2.f));
		}
		return;
	}
	const FVector Point = Beat[BeatIndex % Beat.Num()];
	if (FVector::Dist2D(Point, GetActorLocation()) < 60.0)
	{
		if (PauseUntil <= 0.0)
		{
			PauseUntil = Now + 3.0;
		}
		if (Now >= PauseUntil)
		{
			BeatIndex = (BeatIndex + 1) % Beat.Num();
			PauseUntil = 0.0;
		}
		return;
	}
	WalkTo(Point, 150.f);
	TurnTo(Point, DeltaSeconds);
}

void ALOGuard::WalkTo(const FVector& Point, float Speed)
{
	GetCharacterMovement()->MaxWalkSpeed = Speed;
	AddMovementInput((Point - GetActorLocation()).GetSafeNormal2D());
}

void ALOGuard::TurnTo(const FVector& Point, float DeltaSeconds)
{
	const FVector Toward = Point - GetActorLocation();
	if (!Toward.IsNearlyZero(1.0))
	{
		SetActorRotation(FMath::RInterpTo(GetActorRotation(), FRotator(0, Toward.Rotation().Yaw, 0), DeltaSeconds, 6.f));
	}
}

void ALOGuard::Shoot()
{
	const double Now = GetWorld()->GetTimeSeconds();
	NextShot = Now + ShotInterval * FMath::FRandRange(0.85f, 1.3f);
	const FVector Eye = GetActorLocation() + FVector(0, 0, 64.f);
	const FVector Aim = Target->GetActorLocation() + FVector(0, 0, FMath::FRandRange(-10.f, 50.f));
	const FVector Direction = (Aim - Eye).GetSafeNormal();
	const float Cone = FMath::DegreesToRadians(Spread * (Target->GetVelocity().Size2D() > 300.0 ? 2.f : 1.f) * (Target->bIsCrouched ? 0.85f : 1.f));
	const FVector Line = FMath::VRandCone(Direction, Cone);
	const float Range = SightRange * 1.2f;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(LOGuardFire), false, this);
	FCollisionObjectQueryParams Objects(ECC_WorldStatic);
	Objects.AddObjectTypesToQuery(ECC_WorldDynamic);
	Objects.AddObjectTypesToQuery(ECC_Pawn);
	FHitResult Hit;
	FVector End = Eye + Line * Range;
	if (GetWorld()->LineTraceSingleByObjectType(Hit, Eye, End, Objects, Params))
	{
		End = Hit.ImpactPoint;
		if (ALOCharacter* Victim = Cast<ALOCharacter>(Hit.GetActor()))
		{
			Victim->TakeDamage(Damage, FPointDamageEvent(Damage, Hit, Line, UDamageType::StaticClass()), nullptr, this);
		}
	}
	MulticastShot(Eye, End);
}

void ALOGuard::MulticastShot_Implementation(FVector_NetQuantize From, FVector_NetQuantize To)
{
	if (GetNetMode() != NM_DedicatedServer)
	{
		ALOCharacter::ShowShot(this, GetBody(), From, To);
	}
}

void ALOGuard::RaiseAlarm(ALOPlayerState* By)
{
	const double Now = GetWorld()->GetTimeSeconds();
	// Guards nearby hear it and come to look.
	for (TActorIterator<ALOGuard> It(GetWorld()); It; ++It)
	{
		if (*It != this && !It->bDown && !It->Target && FVector::Dist(It->GetActorLocation(), GetActorLocation()) < 2500.0)
		{
			It->LastSeenAt = LastSeenAt;
			It->Target = Target;
			It->LastSeen = Now - 0.5;
		}
	}
	if (Now - LastAlarm < 30.0)
	{
		return;
	}
	LastAlarm = Now;
	ALOGameMode* GameMode = GetWorld()->GetAuthGameMode<ALOGameMode>();
	if (!GameMode)
	{
		return;
	}
	GameMode->SoundAlarm(this, Post.IsEmpty() ? NSLOCTEXT("LastOut", "GuardsPost", "Guard post") : Post, GetActorLocation(), bMajorPost, 60.f);
	if (By)
	{
		GameMode->ReportSighting(By, LastSeenAt);
	}
}

void ALOGuard::Hurt(ALOPlayerState* By, ALOCharacter* Shooter, float Amount)
{
	if (!HasAuthority() || bDown || !By || Amount <= 0.f)
	{
		return;
	}
	const double Now = GetWorld()->GetTimeSeconds();
	Grudges.Add(By, Now + 90.0);
	Health = FMath::Max(0.f, Health - Amount);
	ForceNetUpdate();
	if (Shooter)
	{
		Target = Shooter;
		LastSeen = Now;
		LastSeenAt = Shooter->GetActorLocation();
		NextShot = FMath::Max(NextShot, Now + 0.4);
	}
	RaiseAlarm(By);
	if (Health <= 0.f)
	{
		GoDown(By);
	}
}

void ALOGuard::GoDown(ALOPlayerState* By)
{
	bDown = true;
	Target = nullptr;
	OnRep_Down();
	ForceNetUpdate();
	if (ALOGameMode* GameMode = GetWorld()->GetAuthGameMode<ALOGameMode>())
	{
		GameMode->AddHeat(By, 1.f);
		if (!LootId.IsNone())
		{
			FLOInventoryData Bag;
			GameMode->GrantRaidLoot(By, LootId, GetActorLocation(), Bag);
			GameMode->DropItems(Bag.Items, GetActorLocation(), ALOZoneVolume::GetZoneAt(GetWorld(), GetActorLocation()));
		}
	}
	UE_LOG(LogLastOut, Log, TEXT("GUARD down %s by %s"), *GetName(), By ? *By->GetPlayerName() : TEXT("?"));
	GetWorldTimerManager().SetTimer(RespawnTimer, this, &ALOGuard::Respawn, FMath::Max(5.f, RespawnSeconds), false);
}

void ALOGuard::Respawn()
{
	TeleportTo(Home.GetLocation(), Home.Rotator());
	Health = MaxHealth;
	bDown = false;
	BeatIndex = 0;
	PauseUntil = 0.0;
	Grudges.Reset();
	OnRep_Down();
	ForceNetUpdate();
}

void ALOGuard::OnRep_Down()
{
	SetActorEnableCollision(!bDown);
	if (bDown)
	{
		GetCharacterMovement()->StopMovementImmediately();
		GetCharacterMovement()->DisableMovement();
	}
	else
	{
		GetCharacterMovement()->SetMovementMode(MOVE_Walking);
	}
}

void ALOGuard::TickLook()
{
	ULOBodyComponent* Body = GetBody();
	if (!Body)
	{
		return;
	}
	FLOPose Pose;
	Pose.Velocity = GetActorRotation().UnrotateVector(GetVelocity());
	if (Target && !bDown)
	{
		const FVector Toward = Target->GetActorLocation() - (GetActorLocation() + FVector(0, 0, 64.f));
		Pose.AimPitch = FMath::Clamp(Toward.Rotation().Pitch, -60.f, 60.f);
	}
	Pose.Stance = 2;
	Pose.bFalling = GetCharacterMovement()->IsFalling();
	Pose.bDead = bDown;
	Body->SetPose(Pose);
}

// ---------------------------------------------------------------- Alarm bell

const FName ALOAlarmBell::BeaconTag(TEXT("AlarmBeacon"));

namespace LOBeacons
{
	// A beacon's own look, kept while any bell drives it, so overlapping alarms restore it correctly.
	struct FOriginal { FLinearColor Color; float Intensity = 0.f; int32 Bells = 0; };
	static TMap<TWeakObjectPtr<UPointLightComponent>, FOriginal> Driven;
}

ALOAlarmBell::ALOAlarmBell()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;
	bReplicates = true;
	SetNetCullDistanceSquared(FMath::Square(ALOAlarmBell::BeaconReach));
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

void ALOAlarmBell::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ALOAlarmBell, bMajor);
}

void ALOAlarmBell::BeginPlay()
{
	Super::BeginPlay();
	if (bMajor)
	{
		bAlwaysRelevant = true;
	}
	if (GetNetMode() == NM_DedicatedServer)
	{
		return;
	}
	// The bell drives the beacon lights around it (the whole Command Key outpost) until it stops ringing.
	for (TActorIterator<APointLight> It(GetWorld()); It; ++It)
	{
		UPointLightComponent* Light = Cast<UPointLightComponent>(It->GetLightComponent());
		if (Light && It->ActorHasTag(BeaconTag) && Light->Mobility == EComponentMobility::Movable && FVector::Dist(It->GetActorLocation(), GetActorLocation()) < BeaconReach)
		{
			LOBeacons::FOriginal& Original = LOBeacons::Driven.FindOrAdd(Light);
			if (Original.Bells++ == 0)
			{
				Original.Color = Light->GetLightColor();
				Original.Intensity = Light->Intensity;
			}
			Beacons.Add(Light);
		}
	}
	SetActorTickEnabled(!Beacons.IsEmpty());
	USoundBase* Bell = LoadObject<USoundBase>(nullptr, TEXT("/Game/LastOut/Audio/S_LO_Alarm.S_LO_Alarm"), nullptr, LOAD_NoWarn | LOAD_Quiet);
	if (!Bell)
	{
		return;
	}
	const float Reach = bMajor ? 14000.f : 5000.f;
	Sound = NewObject<UAudioComponent>(this);
	Sound->SetSound(Bell);
	Sound->bAutoDestroy = false;
	Sound->bOverrideAttenuation = true;
	Sound->AttenuationOverrides.bAttenuate = true;
	Sound->AttenuationOverrides.FalloffDistance = Reach;
	Sound->AttenuationOverrides.AttenuationShapeExtents = FVector(Reach * 0.08f, 0, 0);
	Sound->AttenuationOverrides.DistanceAlgorithm = EAttenuationDistanceModel::NaturalSound;
	Sound->SetVolumeMultiplier(bMajor ? 0.7f : 0.55f);
	Sound->SetupAttachment(RootComponent);
	Sound->RegisterComponent();
	Sound->Play();
}

void ALOAlarmBell::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	// A quick red strobe, bright enough to read from the next rooftop.
	const float Pulse = 0.5f + 0.5f * FMath::Sin(GetWorld()->GetTimeSeconds() * 8.f);
	for (const TWeakObjectPtr<UPointLightComponent>& Beacon : Beacons)
	{
		const LOBeacons::FOriginal* Original = LOBeacons::Driven.Find(Beacon);
		if (UPointLightComponent* Light = Beacon.Get(); Light && Original)
		{
			Light->SetLightColor(FLinearColor(1.f, 0.06f, 0.02f));
			Light->SetIntensity(FMath::Max(Original->Intensity, 4.f) * (0.15f + 2.4f * Pulse));
		}
	}
}

void ALOAlarmBell::EndPlay(const EEndPlayReason::Type Reason)
{
	for (const TWeakObjectPtr<UPointLightComponent>& Beacon : Beacons)
	{
		LOBeacons::FOriginal* Original = LOBeacons::Driven.Find(Beacon);
		if (Original && --Original->Bells <= 0)
		{
			if (UPointLightComponent* Light = Beacon.Get())
			{
				Light->SetLightColor(Original->Color);
				Light->SetIntensity(Original->Intensity);
			}
			LOBeacons::Driven.Remove(Beacon);
		}
	}
	Beacons.Reset();
	Super::EndPlay(Reason);
}
