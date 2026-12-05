#include "World/LOVehicle.h"
#include "Profile/LOProfile.h"

#include "Components/AudioComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/OverlapResult.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Game/LOGameMode.h"
#include "Net/UnrealNetwork.h"
#include "Player/LOCharacter.h"
#include "Player/LOPlayerController.h"
#include "Player/LOPlayerState.h"
#include "Sound/SoundBase.h"
#include "World/LORoadblock.h"
#include "UObject/ConstructorHelpers.h"

#define LOCTEXT_NAMESPACE "LastOut"

/** Origin sits this far above the road. */
static constexpr float RideHeight = 85.f;

ALOVehicle::ALOVehicle()
{
	PrimaryActorTick.bCanEverTick = true;
	bAlwaysRelevant = true;
	SetReplicateMovement(true);
	SetNetUpdateFrequency(30.f);
	Mesh->SetMobility(EComponentMobility::Movable);
	Mesh->SetCollisionObjectType(ECC_WorldDynamic);
	Mesh->SetCollisionResponseToAllChannels(ECR_Block);
	Mesh->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
	Mesh->SetCollisionResponseToChannel(ECC_PhysicsBody, ECR_Ignore);
	Mesh->SetRelativeScale3D(FVector(4.2f, 1.8f, 0.9f));
	Sign->SetText(FText::GetEmpty());
	StatusLight->SetRelativeLocation(FVector(75.f, 0, 10.f));
	StatusLight->SetLightColor(FLinearColor(1.f, 0.9f, 0.7f));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cylinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	for (int32 Index = 0; Index < 4; ++Index)
	{
		UStaticMeshComponent* Wheel = CreateDefaultSubobject<UStaticMeshComponent>(*FString::Printf(TEXT("Wheel%d"), Index));
		Wheel->SetupAttachment(Mesh);
		Wheel->SetUsingAbsoluteScale(true);
		Wheel->SetStaticMesh(Cylinder.Object);
		Wheel->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Wheel->SetRelativeScale3D(FVector(0.75f, 0.75f, 0.3f));
		Wheels.Add(Wheel);
	}
	Engine = CreateDefaultSubobject<UAudioComponent>(TEXT("Engine"));
	Engine->SetupAttachment(Mesh);
	Engine->bAutoActivate = false;
	Engine->bOverrideAttenuation = true;
	Engine->AttenuationOverrides.AttenuationShapeExtents = FVector(300, 0, 0);
	Engine->AttenuationOverrides.FalloffDistance = 2800.f;
}

void ALOVehicle::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ALOVehicle, Kind);
	DOREPLIFETIME(ALOVehicle, OwnerName);
	DOREPLIFETIME(ALOVehicle, Livery);
	DOREPLIFETIME(ALOVehicle, Health);
	DOREPLIFETIME(ALOVehicle, Seats);
	DOREPLIFETIME(ALOVehicle, Trunk);
	DOREPLIFETIME(ALOVehicle, Speed);
	DOREPLIFETIME(ALOVehicle, bFlat);
}

FVector ALOVehicle::GetSeatOffset(int32 Seat) const
{
	static const FVector Offsets[] = { FVector(0, -42, 0), FVector(0, 42, 0), FVector(-110, -42, 8), FVector(-110, 42, 8) };
	const FLOVehicleRow* Row = ULOGameSettings::FindVehicle(Kind);
	return Offsets[FMath::Clamp(Seat, 0, 3)] + (Row ? Row->SeatShift * FVector(1, Seat % 2 ? 1 : -1, 1) : FVector::ZeroVector);
}

void ALOVehicle::Setup(FName InKind, ALOPlayerState* For)
{
	const FLOVehicleRow* Row = ULOGameSettings::FindVehicle(InKind);
	Kind = InKind;
	OwnerName = For->GetPlayerName();
	Livery = LOBoard::Shown(For->WornExtras, TEXT("Livery"));
	Health = Row ? Row->Health : 400.f;
	Trunk.Size = Row ? Row->TrunkSize : FIntPoint(4, 3);
	Seats.SetNum(FMath::Clamp(Row ? Row->Seats : 2, 1, 4));
	LastDriver = For;
	OnRep_Kind();
	ForceNetUpdate();
}

void ALOVehicle::OnRep_Kind()
{
	const FLOVehicleRow* Row = ULOGameSettings::FindVehicle(Kind);
	FVector Half(205, 88, 45);
	WheelRadius = Row ? FMath::Max(10.f, Row->WheelRadius) : 38.f;
	if (UStaticMesh* Body = Row ? Row->Mesh.LoadSynchronous() : nullptr)
	{
		Mesh->SetStaticMesh(Body);
		Mesh->EmptyOverrideMaterials();
		SetActorScale3D(FVector::OneVector);
		Half = Body->GetBounds().BoxExtent;
		StatusLight->SetRelativeLocation(FVector(Half.X + 90.0, 0, 20.0));
		if (Livery == TEXT("LiveryIngot") && GetNetMode() != NM_DedicatedServer)
		{
			// Gold over the body paint only: glass, lights, tyres and trim keep their own materials.
			static const TCHAR* Paints[] = { TEXT("Real_Sport"), TEXT("OffroadCar_Main"), TEXT("FreightOchre"), TEXT("FreightTeal"), TEXT("CarRed"), TEXT("CarBlue"), TEXT("CarWhite") };
			UMaterialInterface* Gold = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/LastOut/Materials/MI_LO_P_GoldMetal.MI_LO_P_GoldMetal"));
			const TArray<FStaticMaterial>& Slots = Body->GetStaticMaterials();
			for (int32 Slot = 0; Gold && Slot < Slots.Num(); ++Slot)
			{
				const FString SlotName = Slots[Slot].MaterialSlotName.ToString();
				for (const TCHAR* Paint : Paints)
				{
					if (SlotName.Contains(Paint))
					{
						Mesh->SetMaterial(Slot, Gold);
						break;
					}
				}
			}
		}
	}
	for (int32 Index = 0; Index < Wheels.Num(); ++Index)
	{
		const FVector Scale = GetActorScale3D();
		FVector At((Index < 2 ? 0.62 : -0.62) * Half.X, 0.92 * Half.Y, -RideHeight + 38.0);
		if (Row && !Row->WheelFront.IsZero())
		{
			At = Index < 2 ? Row->WheelFront : Row->WheelRear;
		}
		At.Y *= Index % 2 ? 1.0 : -1.0;
		Wheels[Index]->SetRelativeLocation(At / Scale);
		if (UStaticMesh* WheelMesh = Row ? Row->WheelMesh.LoadSynchronous() : nullptr)
		{
			Wheels[Index]->SetStaticMesh(WheelMesh);
			Wheels[Index]->SetRelativeScale3D(FVector::OneVector);
		}
	}
}

// ---------------------------------------------------------------- Driving

void ALOVehicle::SetDriveInput(const ALOCharacter* From, float InThrottle, float InSteer)
{
	if (IsDriver(From))
	{
		Throttle = FMath::IsFinite(InThrottle) ? FMath::Clamp(InThrottle, -1.f, 1.f) : 0.f;
		Steer = FMath::IsFinite(InSteer) ? FMath::Clamp(InSteer, -1.f, 1.f) : 0.f;
		LastInputTime = GetWorld()->GetTimeSeconds();
	}
}

void ALOVehicle::PostNetReceiveLocationAndRotation()
{
	const FRepMovement& Net = GetReplicatedMovement();
	TargetLocation = Net.Location;
	TargetRotation = Net.Rotation.Quaternion();
	if (!bHasTarget || FVector::Dist(TargetLocation, GetActorLocation()) > 1500.0)
	{
		SetActorLocationAndRotation(TargetLocation, TargetRotation);
	}
	bHasTarget = true;
}

void ALOVehicle::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (HasAuthority())
	{
		for (TObjectPtr<ALOCharacter>& Seat : Seats)
		{
			if (Seat && (!IsValid(Seat) || Seat->IsDead()))
			{
				if (IsValid(Seat))
				{
					Leave(Seat);
				}
				Seat = nullptr;
			}
		}
		Simulate(DeltaSeconds);
	}
	else if (bHasTarget)
	{
		const float Alpha = FMath::Clamp(DeltaSeconds * 14.f, 0.f, 1.f);
		SetActorLocationAndRotation(FMath::Lerp(GetActorLocation(), TargetLocation, Alpha), FQuat::Slerp(GetActorQuat(), TargetRotation, Alpha));
	}
	if (GetNetMode() != NM_DedicatedServer)
	{
		WheelSpin = FMath::Fmod(WheelSpin + Speed * DeltaSeconds / WheelRadius * 57.3f, 360.f);
		for (int32 Index = 0; Index < Wheels.Num(); ++Index)
		{
			Wheels[Index]->SetRelativeRotation(FQuat(FVector::YAxisVector, FMath::DegreesToRadians(WheelSpin)) * FQuat(FVector::XAxisVector, Index % 2 ? -HALF_PI : HALF_PI)); // Outer face outwards
		}
		const bool bRunning = Seats.Num() > 0 && Seats[0];
		StatusLight->SetIntensity(bRunning ? 25.f : 0.f);
		if (bRunning && !Engine->IsPlaying())
		{
			Engine->SetSound(LoadObject<USoundBase>(nullptr, TEXT("/Game/LastOut/Audio/S_LO_Generator.S_LO_Generator")));
			Engine->Play();
		}
		else if (!bRunning && Engine->IsPlaying())
		{
			Engine->Stop();
		}
		Engine->SetPitchMultiplier(0.8f + FMath::Abs(Speed) / 1300.f);
		Engine->SetVolumeMultiplier(0.35f + FMath::Abs(Speed) / 4000.f);
	}
}

void ALOVehicle::Simulate(float DeltaSeconds)
{
	const FLOVehicleRow* Row = ULOGameSettings::FindVehicle(Kind);
	if (bFlat && GetWorld()->GetTimeSeconds() > FlatUntil)
	{
		bFlat = false;
	}
	const float MaxSpeed = (Row ? Row->MaxSpeed : 1500.f) * (bFlat ? 0.3f : 1.f);
	const float Accel = Row ? Row->Acceleration : 700.f;
	const bool bDriven = Seats.Num() > 0 && Seats[0] && GetWorld()->GetTimeSeconds() - LastInputTime < 0.5;
	const float Gas = bDriven ? Throttle : 0.f;
	if (Gas != 0.f)
	{
		// Braking is stronger than speeding up.
		const bool bBraking = Speed * Gas < 0.f;
		Speed = FMath::Clamp(Speed + Gas * Accel * (bBraking ? 2.5f : 1.f) * DeltaSeconds, -MaxSpeed * 0.35f, MaxSpeed);
	}
	else
	{
		Speed = FMath::FInterpConstantTo(Speed, 0.f, DeltaSeconds, bDriven ? 350.f : 1200.f);
	}

	FRotator Rotation = GetActorRotation();
	const float Grip = FMath::Clamp(FMath::Abs(Speed) / 350.f, 0.f, 1.f) * FMath::Lerp(1.f, 0.55f, FMath::Abs(Speed) / MaxSpeed);
	Rotation.Yaw += (bDriven ? Steer : 0.f) * 85.f * Grip * FMath::Sign(Speed) * DeltaSeconds;

	// Ground height under both axles gives height and pitch.
	const FVector Location = GetActorLocation();
	const FVector Flat = FRotator(0, Rotation.Yaw, 0).Vector();
	FCollisionQueryParams Params(SCENE_QUERY_STAT(LOWheel), false, this);
	auto Ground = [&](const FVector& At, double& OutZ)
	{
		FHitResult Hit;
		const bool bHit = GetWorld()->LineTraceSingleByObjectType(Hit, At + FVector(0, 0, 60), At - FVector(0, 0, 260), FCollisionObjectQueryParams(ECC_WorldStatic), Params);
		OutZ = Hit.ImpactPoint.Z;
		return bHit && Hit.ImpactNormal.Z > 0.6;
	};
	double FrontZ = 0.0, BackZ = 0.0;
	const bool bFront = Ground(Location + Flat * 130.0, FrontZ);
	const bool bBack = Ground(Location - Flat * 130.0, BackZ);
	double Lift = 0.0;
	if (bFront || bBack)
	{
		FrontZ = bFront ? FrontZ : BackZ;
		BackZ = bBack ? BackZ : FrontZ;
		Rotation.Pitch = FMath::FInterpTo(Rotation.Pitch, FMath::RadiansToDegrees(FMath::Atan2(FrontZ - BackZ, 260.0)), DeltaSeconds, 8.f);
		const double Gap = (FrontZ + BackZ) * 0.5 + RideHeight - Location.Z;
		Lift = Gap > -8.0 ? Gap * FMath::Clamp(DeltaSeconds * 12.f, 0.f, 1.f) : 0.0;
		FallSpeed = Gap > -8.0 ? 0.f : FallSpeed + 980.f * DeltaSeconds;
	}
	else
	{
		FallSpeed += 980.f * DeltaSeconds;
	}
	Rotation.Roll = 0.f;
	if (FMath::IsNearlyZero(Speed, 1.f) && FMath::IsNearlyZero(Lift, 0.01) && FallSpeed <= 0.f && Rotation.Equals(GetActorRotation(), 0.01f))
	{
		return;
	}

	if (FMath::Abs(Speed) > ULOGameSettings::Get().RunOverSpeed)
	{
		// People in the way go down instead of stopping the vehicle.
		const FVector Half = Mesh->GetStaticMesh() ? Mesh->GetStaticMesh()->GetBounds().BoxExtent * GetActorScale3D() : FVector(205, 88, 45);
		const FVector Ahead = Flat * (FMath::Sign(Speed) * 25.0 + Speed * DeltaSeconds);
		TArray<FOverlapResult> Found;
		GetWorld()->OverlapMultiByObjectType(Found, Location + Ahead, FRotator(0, Rotation.Yaw, 0).Quaternion(), FCollisionObjectQueryParams(ECC_Pawn), FCollisionShape::MakeBox(FVector(Half.X + 15.0, Half.Y, 70.0)), Params);
		for (const FOverlapResult& One : Found)
		{
			if (ALOCharacter* Person = Cast<ALOCharacter>(One.GetActor()); Person && !Person->Vehicle && !Person->IsDead())
			{
				GetWorld()->GetAuthGameMode<ALOGameMode>()->RunOver(this, Person);
			}
		}
	}

	FHitResult Hit;
	SetActorRotation(Rotation);
	AddActorWorldOffset(Rotation.Vector() * Speed * DeltaSeconds + FVector(0, 0, Lift - FallSpeed * DeltaSeconds), true, &Hit);
	if (Hit.bStartPenetrating)
	{
		AddActorWorldOffset(Hit.Normal * 4.f + FVector(0, 0, 2.f));
	}
	else if (Hit.bBlockingHit)
	{
		if (Hit.ImpactNormal.Z > 0.6)
		{
			FallSpeed = 0.f;
			AddActorWorldOffset(FVector(0, 0, 2.f) + FVector::VectorPlaneProject(Rotation.Vector() * Speed * DeltaSeconds, Hit.ImpactNormal), true);
		}
		else if (ALORoadblock* Block = Cast<ALORoadblock>(Hit.GetActor()))
		{
			// A checkpoint: hit it hard enough and it gives way; the car loses most of its speed either way.
			const float Impact = FMath::Abs(Speed);
			Block->Rammed(this, Impact);
			Speed *= Block->IsActorBeingDestroyed() ? 0.55f : -0.2f;
			Health = FMath::Max(40.f, Health - Impact * 0.04f);
		}
		else
		{
			const float Impact = FMath::Abs(Speed);
			Speed *= -0.25f;
			if (Impact > 900.f)
			{
				Health = FMath::Max(40.f, Health - Impact * 0.03f); // Crashes wear it down but never destroy it.
			}
		}
	}
	if (GetActorLocation().Z < -4000.0)
	{
		Destroy();
	}
}

void ALOVehicle::Puncture(float Seconds)
{
	bFlat = true;
	FlatUntil = GetWorld()->GetTimeSeconds() + Seconds;
	Speed *= 0.5f;
	UE_LOG(LogLastOut, Log, TEXT("PUNCTURE %s for %.0fs"), *Kind.ToString(), Seconds);
	if (ALOCharacter* Driver = Seats.Num() > 0 ? Seats[0].Get() : nullptr)
	{
		if (ALOPlayerController* PC = Cast<ALOPlayerController>(Driver->GetController()))
		{
			PC->ClientNotify(LOCTEXT("Flat", "Spike strip! The tyres are shredded: you can only crawl for a while."));
		}
	}
}

// ---------------------------------------------------------------- Riders

FText ALOVehicle::GetInteractPrompt(const ALOCharacter* User) const
{
	const FLOVehicleRow* Row = ULOGameSettings::FindVehicle(Kind);
	return FText::Format(LOCTEXT("Ride", "Get in: {0}   [T] trunk ({1})"), Row ? Row->DisplayName : FText::FromName(Kind), FText::AsNumber(Trunk.Items.Num()));
}

bool ALOVehicle::CanInteract(const ALOCharacter* User, FText& OutReason) const
{
	const ALOPlayerState* PS = User ? User->GetPlayerState<ALOPlayerState>() : nullptr;
	if (!PS || User->Vehicle || User->bSurrendered)
	{
		return false;
	}
	OutReason = LOCTEXT("RideFull", "No seat free.");
	if (!Seats.Contains(nullptr))
	{
		return false;
	}
	// An empty vehicle can be taken by a Raider. Otherwise it is for its owner and their crew.
	OutReason = LOCTEXT("RideOwner", "This is not your ride.");
	return OwnerName == PS->GetPlayerName() || PS->IsAllyOf(OwnerName) || (PS->PlayerRole == ELOPlayerRole::Raider && (Seats.Num() == 0 || !Seats[0]));
}

void ALOVehicle::OnInteractCompleted(ALOCharacter* User)
{
	const int32 Seat = Seats.IndexOfByKey(nullptr);
	if (Seat == INDEX_NONE)
	{
		return;
	}
	Seats[Seat] = User;
	if (Seat == 0)
	{
		LastDriver = User->GetPlayerState<ALOPlayerState>();
		Throttle = Steer = 0.f;
	}
	Mesh->IgnoreActorWhenMoving(User, true);
	User->SetVehicle(this, Seat);
	ForceNetUpdate();
}

void ALOVehicle::Leave(ALOCharacter* Rider)
{
	const int32 Seat = Seats.IndexOfByKey(Rider);
	if (Seat == INDEX_NONE)
	{
		return;
	}
	Seats[Seat] = nullptr;
	// First clear spot beside, behind or on top.
	const FVector Spots[] = { FVector(0, Seat % 2 ? 190 : -190, 40), FVector(0, Seat % 2 ? -190 : 190, 40), FVector(-320, 0, 40), FVector(320, 0, 40), FVector(0, 0, 220) };
	FVector Chosen = GetActorTransform().TransformPositionNoScale(Spots[4]);
	for (const FVector& Spot : Spots)
	{
		const FVector At = GetActorTransform().TransformPositionNoScale(Spot) + FVector(0, 0, 20);
		FCollisionQueryParams Params(SCENE_QUERY_STAT(LOExit), false, Rider);
		FHitResult Wall;
		if (!GetWorld()->OverlapBlockingTestByProfile(At, FQuat::Identity, TEXT("Pawn"), FCollisionShape::MakeCapsule(38.f, 94.f), Params)
			&& !GetWorld()->LineTraceSingleByObjectType(Wall, GetActorLocation() + FVector(0, 0, 60), At, FCollisionObjectQueryParams(ECC_WorldStatic), Params))
		{
			Chosen = At;
			break;
		}
	}
	Mesh->IgnoreActorWhenMoving(Rider, false);
	Rider->SetVehicle(nullptr, 0);
	Rider->TeleportTo(Chosen, FRotator(0, GetActorRotation().Yaw, 0), false, true);
	ForceNetUpdate();
}

void ALOVehicle::Hurt(const ALOPlayerState* By, float Damage)
{
	if (!By || By->PlayerRole == ELOPlayerRole::Settler || Health <= 0.f || !ULOGameSettings::FindZone(ALOZoneVolume::GetZoneAt(GetWorld(), GetActorLocation())).bAllowPvP)
	{
		return;
	}
	Health -= Damage;
	if (Health <= 0.f)
	{
		const FName Zone = ALOZoneVolume::GetZoneAt(GetWorld(), GetActorLocation());
		for (int32 Index = 0; Index < Seats.Num(); ++Index)
		{
			if (Seats[Index])
			{
				Leave(Seats[Index]);
			}
		}
		GetWorld()->GetAuthGameMode<ALOGameMode>()->DropItems(MoveTemp(Trunk.Items), GetActorLocation() + FVector(0, 0, 80), Zone);
		Trunk.Items.Reset();
		UE_LOG(LogLastOut, Log, TEXT("VEHICLE destroyed %s"), *Kind.ToString());
		Destroy();
	}
}

void ALOVehicle::EndPlay(const EEndPlayReason::Type Reason)
{
	if (HasAuthority() && Reason == EEndPlayReason::Destroyed)
	{
		for (int32 Index = 0; Index < Seats.Num(); ++Index)
		{
			if (Seats[Index])
			{
				Leave(Seats[Index]);
			}
		}
	}
	Super::EndPlay(Reason);
}

// ---------------------------------------------------------------- Motor pool

ALOMotorPool::ALOMotorPool()
{
	SetArtName(TEXT("SM_LO_KioskOchre"));
	Sign->SetText(LOCTEXT("SignMotor", "MOTOR POOL"));
	StatusLight->SetLightColor(FLinearColor(1.f, 0.8f, 0.2f));
}

FText ALOMotorPool::GetInteractPrompt(const ALOCharacter* User) const { return LOCTEXT("UseMotor", "Get a vehicle"); }

bool ALOMotorPool::CanInteract(const ALOCharacter* User, FText& OutReason) const
{
	const ALOPlayerState* PS = User ? User->GetPlayerState<ALOPlayerState>() : nullptr;
	OutReason = LOCTEXT("MotorHot", "Not while you are hot.");
	return PS && !PS->bIncidentActive;
}

void ALOMotorPool::OnInteractCompleted(ALOCharacter* User)
{
	if (ALOPlayerController* PC = User->GetController<ALOPlayerController>())
	{
		PC->ClientOpenPage(uint8(ELOMenuPage::Vehicles));
	}
}

#undef LOCTEXT_NAMESPACE
