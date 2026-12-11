#include "Player/LOCharacter.h"

#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/DamageEvents.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Game/LOGameMode.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "Interaction/LOInteraction.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInterface.h"
#include "Net/UnrealNetwork.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "Player/LOBody.h"
#include "Player/LOMovement.h"
#include "Player/LOPlayerController.h"
#include "Player/LOPlayerState.h"
#include "Engine/StaticMeshSocket.h"
#include "Player/LOSounds.h"
#include "TimerManager.h"
#include "World/LOAmbientNpc.h"
#include "World/LOGuard.h"
#include "World/LOSecurity.h"
#include "World/LOVehicle.h"
#include "World/LOWater.h"
#include "World/LOWorldActors.h"

static constexpr float WalkSpeed = 420.f;
static constexpr float SprintSpeed = 650.f;
static constexpr float AimSpeed = 300.f;
static constexpr float CrouchSpeed = 200.f;
const FName ALOCharacter::SightSocket(TEXT("Sight"));

ALOCharacter::ALOCharacter(const FObjectInitializer& Initializer)
	: Super(Initializer.SetDefaultSubobjectClass<ULOBodyComponent>(ACharacter::MeshComponentName).SetDefaultSubobjectClass<ULOMovement>(ACharacter::CharacterMovementComponentName))
{
	PrimaryActorTick.bCanEverTick = true;
	bUseControllerRotationYaw = true;
	GetCapsuleComponent()->InitCapsuleSize(36.f, 92.f);
	GetCharacterMovement()->MaxWalkSpeed = WalkSpeed;
	GetCharacterMovement()->JumpZVelocity = 480.f;
	GetCharacterMovement()->AirControl = 0.3f;
	GetCharacterMovement()->GetNavAgentPropertiesRef().bCanCrouch = true;
	GetCharacterMovement()->SetCrouchedHalfHeight(60.f);
	GetCharacterMovement()->MaxWalkSpeedCrouched = CrouchSpeed;
	CrouchedEyeHeight = 40.f;

	GetMesh()->SetRelativeLocationAndRotation(FVector(0, 0, -92.f), FRotator(0, -90.f, 0));
	GetMesh()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Interaction = CreateDefaultSubobject<ULOInteractionComponent>(TEXT("Interaction"));

	Boom = CreateDefaultSubobject<USpringArmComponent>(TEXT("Boom"));
	Boom->SetupAttachment(RootComponent);
	Boom->SetRelativeLocation(FVector(0, 0, 60.f));
	Boom->TargetArmLength = 280.f;
	Boom->SocketOffset = FVector(0, 55.f, 15.f);
	Boom->bUsePawnControlRotation = true;
	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(Boom);
}

void ALOCharacter::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ALOCharacter, Health);
	DOREPLIFETIME(ALOCharacter, Armor);
	DOREPLIFETIME_CONDITION(ALOCharacter, Breath, COND_OwnerOnly);
	DOREPLIFETIME(ALOCharacter, Knock);
	DOREPLIFETIME_CONDITION(ALOCharacter, Loaded, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(ALOCharacter, ReloadUntil, COND_OwnerOnly);
	DOREPLIFETIME(ALOCharacter, Vehicle);
	DOREPLIFETIME(ALOCharacter, VehicleSeat);
	DOREPLIFETIME(ALOCharacter, bDead);
	DOREPLIFETIME(ALOCharacter, bDetained);
	DOREPLIFETIME(ALOCharacter, bWorking);
	DOREPLIFETIME(ALOCharacter, bSurrendered);
	DOREPLIFETIME(ALOCharacter, Gesture);
	// The owner sets these itself.
	DOREPLIFETIME_CONDITION(ALOCharacter, bAiming, COND_SkipOwner);
	DOREPLIFETIME_CONDITION(ALOCharacter, bSights, COND_SkipOwner);
}

void ALOCharacter::ServerGesture_Implementation(uint8 Which)
{
	if (bDead || Knock.bDown || Which == 0 || Which >= uint8(ELOGesture::Count))
	{
		return;
	}
	Gesture = Which;
	ForceNetUpdate();
	GetWorldTimerManager().SetTimer(GestureTimer, this, &ALOCharacter::ClearGesture, Which == uint8(ELOGesture::Wave) ? 2.6f : 2.f, false);
}

void ALOCharacter::ClearGesture()
{
	Gesture = 0;
	ForceNetUpdate();
}

void ALOCharacter::Landed(const FHitResult& Hit)
{
	Super::Landed(Hit);
	if (GetNetMode() != NM_DedicatedServer && !bDead)
	{
		LOSound::Step(this, GetActorLocation() - FVector(0, 0, 90), 0.f, true);
	}
}

void ALOCharacter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (HasAuthority())
	{
		bWorking = Interaction->GetState().Target != nullptr;
		if (ALOPlayerState* PS = GetPlayerState<ALOPlayerState>())
		{
			PS->LastPawnLocation = GetActorLocation();
			PS->LastPawnRotation = GetActorRotation();
			PS->ZoneId = ALOZoneVolume::GetZoneAt(GetWorld(), GetActorLocation());
			PS->RefreshShown();
			TickWeapon(PS);
		}
		TickBreath(DeltaSeconds);
	}
	if (ALOVehicle* Car = PassThrough.Get(); Car && !Knock.bDown && FVector::Dist2D(Car->GetActorLocation(), GetActorLocation()) > 400.0)
	{
		SetPassThrough(nullptr);
	}
	if ((HasAuthority() || IsLocallyControlled()) && bAiming && !CanAim())
	{
		bAiming = bSights = false;
		ApplySpeed();
	}
	if (GetNetMode() != NM_DedicatedServer)
	{
		TickLook();
		if (IsLocallyControlled())
		{
			TickCamera(DeltaSeconds);
		}
	}
}

void ALOCharacter::PossessedBy(AController* NewController)
{
	Super::PossessedBy(NewController);
	Health = GetMaxHealth();
	RefreshLook();
}

void ALOCharacter::OnMovementModeChanged(EMovementMode PrevMovementMode, uint8 PreviousCustomMode)
{
	Super::OnMovementModeChanged(PrevMovementMode, PreviousCustomMode);
	UCharacterMovementComponent* Move = GetCharacterMovement();
	if (HasAuthority() && PrevMovementMode == MOVE_None && Move->MovementMode != MOVE_None && Move->HasPredictionData_Server())
	{
		// The owner sends no moves while movement is off. Without this the server makes up for the whole pause in one forced
		// step and then refuses real moves until the owner's clock has caught up.
		FNetworkPredictionData_Server_Character* Data = Move->GetPredictionData_Server_Character();
		Data->ServerTimeStamp = GetWorld()->GetTimeSeconds();
		Data->ResetForcedUpdateState();
	}
}

void ALOCharacter::OnRep_PlayerState()
{
	Super::OnRep_PlayerState();
	RefreshLook();
}

ULOBodyComponent* ALOCharacter::GetBody() const { return Cast<ULOBodyComponent>(GetMesh()); }

void ALOCharacter::RefreshLook()
{
	ULOBodyComponent* Body = GetBody();
	const ALOPlayerState* PS = GetPlayerState<ALOPlayerState>();
	if (!Body || GetNetMode() == NM_DedicatedServer)
	{
		return;
	}
	const ELOPlayerRole CurrentRole = PS ? PS->PlayerRole : ELOPlayerRole::Settler;
	auto MeshOf = [](FName ItemId) { const FLOItemRow* Row = ItemId.IsNone() ? nullptr : ULOGameSettings::FindItem(ItemId); return Row ? Row->WornMesh : FName(); };
	FLOOutfit Outfit;
	Outfit.bFemale = PS && PS->Body == 1;
	Outfit.Skin = ULOGameSettings::GetSkinColor(PS ? PS->Skin : 1);
	Outfit.Mark = PS ? PS->Mark : 0;
	if (CurrentRole == ELOPlayerRole::Bluefor)
	{
		// Military police: light blue long sleeves under a dark carrier, dark navy trousers, blue helmet from rank 2.
		Outfit.Shirt = FLinearColor(0.28f, 0.42f, 0.7f);
		Outfit.Trousers = FLinearColor(0.012f, 0.016f, 0.035f);
		Outfit.Trim = ULOGameSettings::GetRank(PS->RankIndex).Trim;
		Outfit.Mark = 0;
		Outfit.Headwear = PS->RankIndex >= 2 ? TEXT("SM_LO_Helmet") : FName(TEXT("SM_LO_Cap"));
		Outfit.Torso = PS->RankIndex >= 1 ? TEXT("SM_LO_VestHeavy") : TEXT("SM_LO_Vest");
		Outfit.Weapon = PS->RankIndex >= 1 ? TEXT("/Game/Weapons/Rifle/Meshes/SM_Rifle.SM_Rifle") : TEXT("/Game/Weapons/Pistol/Meshes/SM_Pistol.SM_Pistol");
	}
	else if (CurrentRole == ELOPlayerRole::Raider)
	{
		static const FLinearColor Hoodies[] = { FLinearColor(0.02f, 0.02f, 0.024f), FLinearColor(0.16f, 0.012f, 0.015f), FLinearColor(0.05f, 0.02f, 0.11f), FLinearColor(0.03f, 0.06f, 0.035f) };
		Outfit.Shirt = Hoodies[GetTypeHash(PS->GetPlayerName()) % UE_ARRAY_COUNT(Hoodies)];
		Outfit.Trousers = FLinearColor(0.03f, 0.03f, 0.034f);
		Outfit.Headwear = FName(TEXT("SM_LO_Beanie"));
		Outfit.Face = PS->bMaskOn ? LOBoard::MaskMesh(PS->WornMask) : FName();
		const FName Gun = MeshOf(PS->ShownWeapon);
		Outfit.Weapon = Gun.IsNone() ? FName(TEXT("/Game/Weapons/Pistol/Meshes/SM_Pistol.SM_Pistol")) : Gun;
	}
	else
	{
		// Base clothing: a green army shirt, field-brown trousers, boots. A few shades so a crowd is not all one colour.
		static const FLinearColor Tops[] = { FLinearColor(0.05f, 0.09f, 0.03f), FLinearColor(0.08f, 0.11f, 0.04f), FLinearColor(0.035f, 0.065f, 0.035f), FLinearColor(0.1f, 0.1f, 0.05f) };
		static const FLinearColor Bottoms[] = { FLinearColor(0.075f, 0.065f, 0.04f), FLinearColor(0.055f, 0.06f, 0.035f), FLinearColor(0.11f, 0.085f, 0.05f) };
		const uint32 Hash = GetTypeHash(PS ? PS->GetPlayerName() : FString());
		Outfit.Shirt = Tops[Hash % UE_ARRAY_COUNT(Tops)];
		Outfit.Trousers = Bottoms[(Hash / 7) % UE_ARRAY_COUNT(Bottoms)];
	}
	// Anyone with something in the bag wears it, so a loaded Raider looks loaded.
	if (CurrentRole != ELOPlayerRole::Bluefor)
	{
		Outfit.Pack = FName(TEXT("SM_LO_Pack"));
		Outfit.Torso = PS ? MeshOf(PS->ShownArmor) : FName();
		if (const FName Helmet = PS ? MeshOf(PS->ShownHelmet) : FName(); !Helmet.IsNone())
		{
			Outfit.Headwear = Helmet;
		}
	}
	Outfit.Style = PS ? PS->Style : 0;
	const FLOStyle Style = FLOStyle::Unpack(Outfit.Style);
	if (CurrentRole == ELOPlayerRole::Settler)
	{
		Outfit.Shirt = Style.Top > 0 ? FLOStyle::TopColorOf(Style.Top) : Outfit.Shirt;
		Outfit.Trousers = Style.Bottom > 0 ? FLOStyle::BottomColorOf(Style.Bottom) : Outfit.Trousers;
	}
	else if (CurrentRole == ELOPlayerRole::Raider && Style.Top > 0)
	{
		// The hoodie takes the chosen colour, a shade darker.
		Outfit.Shirt = FLOStyle::TopColorOf(Style.Top) * 0.7f;
	}
	// Operation Board rewards on show. On duty only the tattoo stays: the uniform has no room for the rest.
	if (PS)
	{
		auto MeshFor = [](FName Id) { return Id.IsNone() ? FName() : FName(*(TEXT("SM_LO_") + Id.ToString())); };
		Outfit.Tattoo = MeshFor(LOBoard::Shown(PS->WornExtras, TEXT("Tattoo")));
		if (CurrentRole != ELOPlayerRole::Bluefor)
		{
			Outfit.Patch = MeshFor(LOBoard::Shown(PS->WornExtras, TEXT("Patch")));
			Outfit.Charm = MeshFor(LOBoard::Shown(PS->WornExtras, TEXT("Charm")));
		}
	}
	Body->Dress(Outfit);
	// Equip sound when the gun in hand changes (not on the first dressing).
	const FName Gun = Body->GetWeaponName();
	if (Gun != ShownGun && !ShownGun.IsNone() && !Gun.IsNone() && !bDead)
	{
		LOSound::Equip(this, LOSound::GunFor(Gun), GetActorLocation());
	}
	ShownGun = Gun.IsNone() ? ShownGun : Gun;
	OnLookChanged();
}

void ALOCharacter::TickLook()
{
	ULOBodyComponent* Body = GetBody();
	if (!Body || bRagdoll)
	{
		return;
	}
	const ALOPlayerState* PS = GetPlayerState<ALOPlayerState>();
	const ELOPlayerRole CurrentRole = PS ? PS->PlayerRole : ELOPlayerRole::Settler;
	const FLOItemRow* Gun = PS && !PS->ShownWeapon.IsNone() ? ULOGameSettings::FindItem(PS->ShownWeapon) : nullptr;
	FLOPose Pose;
	Pose.Velocity = GetActorRotation().UnrotateVector(GetVelocity());
	Pose.AimPitch = FMath::Clamp(FRotator::NormalizeAxis(GetBaseAimRotation().Pitch), -60.f, 60.f);
	Pose.Stance = CurrentRole == ELOPlayerRole::Raider ? (Gun && Gun->Slot == ELOGearSlot::Primary ? 2 : 1) : CurrentRole == ELOPlayerRole::Bluefor ? (PS->RankIndex >= 1 ? 2 : 1) : 0;
	Pose.bFalling = GetCharacterMovement()->IsFalling();
	Pose.bCrouched = bIsCrouched;
	Pose.bSwimming = IsSwimming() && !Vehicle;
	// Taken into custody: kneeling in cuffs, not lying dead.
	Pose.bDead = bDead && !bDetained;
	Pose.bCuffed = bDetained;
	Pose.Gesture = Gesture;
	// Riders face the way the vehicle points, wherever they are looking.
	const FRotator Upright(0, -90.f, 0);
	if (Vehicle)
	{
		Body->SetWorldRotation(Vehicle->GetActorQuat() * Upright.Quaternion());
	}
	else if (bWasRiding)
	{
		Body->SetRelativeRotation(Upright);
	}
	bWasRiding = Vehicle != nullptr;
	const FLOVehicleRow* Ride = Vehicle ? ULOGameSettings::FindVehicle(Vehicle->Kind) : nullptr;
	if (const bool bInside = Ride && Ride->bClosed; Body->bHiddenInGame != bInside)
	{
		Body->SetHiddenInGame(bInside, true);
	}
	Pose.bSeated = Vehicle != nullptr;
	Pose.bDriving = Vehicle && VehicleSeat == 0;
	Pose.bHandsUp = bSurrendered;
	Pose.bReach = bWorking || ReloadUntil > 0.0;
	Pose.bMasking = PS && PS->MaskReadyTime > 0.0;
	Body->SetPose(Pose);
	Body->UpdateCuffs(bDetained);

	if (GetCharacterMovement()->IsMovingOnGround() && !Vehicle && !bDead)
	{
		// One step per stride length; strides get longer as the pace picks up.
		const float Speed = GetVelocity().Size2D();
		StepDistance += Speed * GetWorld()->GetDeltaSeconds();
		if (StepDistance > FMath::GetMappedRangeValueClamped(FVector2f(150.f, 650.f), FVector2f(85.f, 165.f), Speed))
		{
			StepDistance = 0.f;
			LOSound::Step(this, GetActorLocation() - FVector(0, 0, 90), Speed, false);
		}
	}
}

void ALOCharacter::SetVehicle(ALOVehicle* NewVehicle, int32 Seat)
{
	Vehicle = NewVehicle;
	VehicleSeat = uint8(Seat);
	Interaction->CancelActive(FText::GetEmpty());
	OnRep_Vehicle();
	ForceNetUpdate();
}

void ALOCharacter::OnRep_Vehicle()
{
	UCharacterMovementComponent* Move = GetCharacterMovement();
	if (Vehicle)
	{
		Move->StopMovementImmediately();
		Move->DisableMovement();
		Move->SetComponentTickEnabled(false);
		// Still hit by shots, but never pushes the vehicle around.
		GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
		GetCapsuleComponent()->SetCollisionResponseToAllChannels(ECR_Ignore);
		AttachToComponent(Vehicle->Mesh, FAttachmentTransformRules(EAttachmentRule::KeepWorld, false));
		SetActorLocation(Vehicle->GetActorTransform().TransformPositionNoScale(Vehicle->GetSeatOffset(VehicleSeat)));
		Boom->TargetArmLength = 650.f;
	}
	else
	{
		DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
		GetCapsuleComponent()->SetCollisionProfileName(TEXT("Pawn"));
		if (!bDead)
		{
			GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
			Move->SetComponentTickEnabled(true);
			Move->SetMovementMode(MOVE_Falling);
		}
		SetActorRotation(FRotator(0, GetActorRotation().Yaw, 0));
		Boom->TargetArmLength = 280.f;
	}
}

void ALOCharacter::ServerLeaveVehicle_Implementation()
{
	if (Vehicle)
	{
		Vehicle->Leave(this);
	}
}

void ALOCharacter::ServerDrive_Implementation(float Throttle, float Steer)
{
	if (Vehicle && !bDead)
	{
		Vehicle->SetDriveInput(this, Throttle, Steer);
	}
}

void ALOCharacter::SetSprinting(bool bSprint)
{
	if (Knock.bDown)
	{
		return;
	}
	bSprintHeld = bSprint;
	ApplySpeed();
	if (!HasAuthority())
	{
		ServerSetSprinting(bSprint);
	}
}

void ALOCharacter::ServerSetSprinting_Implementation(bool bSprint)
{
	if (Knock.bDown)
	{
		return;
	}
	bSprintHeld = bSprint;
	ApplySpeed();
}

void ALOCharacter::ApplySpeed()
{
	// Aiming walks; sprint only counts with the gun down. Crouched speed is the movement component's own.
	GetCharacterMovement()->MaxWalkSpeed = bAiming ? AimSpeed : bSprintHeld ? SprintSpeed : WalkSpeed;
	GetCharacterMovement()->MaxSwimSpeed = bSprintHeld ? ULOMovement::SwimSprintSpeed : ULOMovement::SwimSpeed;
}

bool ALOCharacter::IsSwimming() const
{
	return GetCharacterMovement()->IsSwimming();
}

bool ALOCharacter::IsUnderWater() const
{
	float Surface = 0.f;
	const ULOWaterSubsystem* Water = ULOWaterSubsystem::Get(this);
	return Water && Water->SurfaceAt(GetPawnViewLocation(), Surface);
}

void ALOCharacter::Jump()
{
	if (IsSwimming())
	{
		UnCrouch();
		return;
	}
	Super::Jump();
}

void ALOCharacter::TickBreath(float DeltaSeconds)
{
	if (bDead)
	{
		Breath = MaxBreath;
		return;
	}
	if (!IsSwimming() || !IsUnderWater())
	{
		// A few breaths at the surface fill the lungs again.
		Breath = FMath::Min(MaxBreath, Breath + DeltaSeconds * 4.f);
		return;
	}
	Breath = FMath::Max(0.f, Breath - DeltaSeconds);
	if (Breath <= 0.f)
	{
		// Drowning: straight off health, armour does not help.
		Health = FMath::Max(0.f, Health - DeltaSeconds * 10.f);
		if (Health <= 0.f)
		{
			Die();
		}
	}
}

bool ALOCharacter::IsSprinting() const
{
	return bSprintHeld && !bAiming && !bIsCrouched && !Vehicle && !IsSwimming() && GetVelocity().Size2D() > WalkSpeed + 20.0;
}

bool ALOCharacter::CanShootNow() const
{
	return !IsSprinting() && (Vehicle || (!GetCharacterMovement()->IsFalling() && !IsSwimming()));
}

float ALOCharacter::GetSpreadScale() const
{
	float Scale = GetVelocity().Size2D() > 200.0 ? 1.8f : 1.f;
	if (bIsCrouched)
	{
		Scale *= 0.7f;
	}
	if (bSights)
	{
		Scale *= 0.35f;
	}
	else if (bAiming)
	{
		Scale *= 0.6f;
	}
	return Scale;
}

bool ALOCharacter::CanAim() const
{
	const ALOPlayerState* PS = GetPlayerState<ALOPlayerState>();
	return PS && PS->PlayerRole != ELOPlayerRole::Settler && !bDead && !bDetained && !Knock.bDown && !bSurrendered && !(Vehicle && VehicleSeat == 0) && !IsSwimming();
}

void ALOCharacter::SetAim(bool bAim)
{
	bAiming = bAim && CanAim();
	bSights = bSights && bAiming;
	ApplySpeed();
	if (!HasAuthority())
	{
		ServerSetAim(bAiming, bSights);
	}
}

void ALOCharacter::ToggleSights()
{
	if (bAiming)
	{
		bSights = !bSights;
		if (!HasAuthority())
		{
			ServerSetAim(bAiming, bSights);
		}
	}
}

void ALOCharacter::ServerSetAim_Implementation(bool bAim, bool bSightsOn)
{
	bAiming = bAim && CanAim();
	bSights = bSightsOn && bAiming;
	ApplySpeed();
}

void ALOCharacter::ToggleCrouch()
{
	// In the water crouch is a dive; bIsCrouched stays off there, so the wish is what gets toggled.
	if (bIsCrouched || GetCharacterMovement()->bWantsToCrouch)
	{
		UnCrouch();
	}
	else if (!Vehicle && !bDead && !Knock.bDown && !bSurrendered && !GetCharacterMovement()->IsFalling())
	{
		Crouch();
	}
}

void ALOCharacter::TickCamera(float DeltaSeconds)
{
	ULOBodyComponent* Body = GetBody();
	const float Pace = 1.f - FMath::Exp(-DeltaSeconds * 14.f);
	SightsBlend += ((bSights ? 1.f : 0.f) - SightsBlend) * Pace;
	if (!Vehicle)
	{
		Boom->TargetArmLength = FMath::Lerp(Boom->TargetArmLength, bAiming ? 140.f : 280.f, Pace);
		Boom->SocketOffset = FMath::Lerp(Boom->SocketOffset, bAiming ? FVector(0, 62.f, 8.f) : FVector(0, 55.f, 15.f), Pace);
	}
	const float WantFov = BaseFov * (bSights ? 0.62f : bAiming ? 0.8f : 1.f);
	Camera->SetFieldOfView(FMath::Lerp(Camera->FieldOfView, WantFov, Pace));
	if (SightsBlend > 0.01f)
	{
		// The camera moves into the head. Halfway there the body goes out of the owner's sight and the gun is held up
		// to the camera (ULOBodyComponent::HoldGunToView), its sight point on the centre line just ahead of the eye.
		Camera->SetWorldLocation(FMath::Lerp(Boom->GetSocketLocation(USpringArmComponent::SocketName), GetPawnViewLocation(), SightsBlend));
	}
	else if (!Camera->GetRelativeLocation().IsNearlyZero())
	{
		Camera->SetRelativeLocation(FVector::ZeroVector);
	}
	if (Body)
	{
		const bool bFirstPerson = SightsBlend > 0.5f;
		const TCHAR* From = TEXT("none");
		const FVector Sight = GetSightPoint(&From);
		Body->SetFirstPerson(bFirstPerson);
		Body->HoldGunToView(bFirstPerson ? Camera.Get() : nullptr, Sight, GetSightAhead());
		if (bFirstPerson && !bGunAtEye)
		{
			const UStaticMeshComponent* Gun = Body->GetWeaponComponent();
			UE_LOG(LogLastOut, Log, TEXT("SIGHTS %s holds %s up, sight %s from the %s, %.0f cm out"), *GetNameSafe(GetPlayerState()),
				Gun && Gun->GetStaticMesh() ? *Gun->GetStaticMesh()->GetName() : TEXT("no gun"), *Sight.ToCompactString(), From, GetSightAhead());
		}
		bGunAtEye = bFirstPerson;
	}
}

float ALOCharacter::GetSightAhead() const
{
	const ALOPlayerState* Holder = GetPlayerState<ALOPlayerState>();
	const FLOItemRow* Row = Holder && !Holder->ShownWeapon.IsNone() ? ULOGameSettings::FindItem(Holder->ShownWeapon) : nullptr;
	return Row && Row->Slot == ELOGearSlot::Primary ? 18.f : 40.f;
}

FVector ALOCharacter::GetSightPoint(const TCHAR** OutFrom) const
{
	const ULOBodyComponent* Worn = GetBody();
	const UStaticMeshComponent* Gun = Worn ? Worn->GetWeaponComponent() : nullptr;
	const UStaticMesh* GunMesh = Gun ? Gun->GetStaticMesh() : nullptr;
	if (!GunMesh)
	{
		return FVector::ZeroVector;
	}
	if (const UStaticMeshSocket* Socket = GunMesh->FindSocket(SightSocket))
	{
		if (OutFrom) { *OutFrom = TEXT("Sight socket"); }
		return Socket->RelativeLocation;
	}
	const ALOPlayerState* Holder = GetPlayerState<ALOPlayerState>();
	const FLOItemRow* Row = Holder && !Holder->ShownWeapon.IsNone() ? ULOGameSettings::FindItem(Holder->ShownWeapon) : nullptr;
	if (Row && !Row->SightOffset.IsZero())
	{
		if (OutFrom) { *OutFrom = TEXT("item row"); }
		return Row->SightOffset;
	}
	// No sight on record (the stock sidearm and rifle): level with the top of the gun, towards its back end (barrel
	// along +Y), where the notch usually is.
	if (OutFrom) { *OutFrom = TEXT("top of the gun"); }
	const FBox Box = GunMesh->GetBoundingBox();
	return FVector(Box.GetCenter().X, Box.Min.Y + (Box.Max.Y - Box.Min.Y) * 0.3f, Box.Max.Z);
}

void ALOCharacter::TryFire(const FVector& AimPoint)
{
	const ALOPlayerState* PS = GetPlayerState<ALOPlayerState>();
	const double Now = GetWorld()->GetTimeSeconds();
	if (PS && !bDead && !Knock.bDown && !bSurrendered && !(Vehicle && VehicleSeat == 0) && PS->PlayerRole != ELOPlayerRole::Settler && CanShootNow() && Now - LastLocalFireTime >= PS->GetWeapon().Interval)
	{
		LastLocalFireTime = Now;
		if (Loaded <= 0 && ReloadUntil <= 0.0)
		{
			LOSound::DryFire(this, GetActorLocation());
		}
		ServerFire(AimPoint);
	}
}

void ALOCharacter::ServerFire_Implementation(FVector_NetQuantize AimPoint)
{
	ALOPlayerState* PS = GetPlayerState<ALOPlayerState>();
	const double Now = GetWorld()->GetTimeSeconds();
	if (bDead || Knock.bDown || bSurrendered || (Vehicle && VehicleSeat == 0) || !PS || PS->PlayerRole == ELOPlayerRole::Settler || PS->CellSeconds > 0 || ReloadUntil > 0.0 || !CanShootNow())
	{
		return;
	}
	const FLOWeaponStats Weapon = PS->GetWeapon();
	// 10% slack absorbs network jitter without allowing a faster weapon.
	if (Now - LastFireTime < Weapon.Interval * 0.9f)
	{
		return;
	}
	if (Loaded <= 0)
	{
		ServerReload_Implementation();
		return;
	}
	// The shot always starts from the server's own eye position. The client only supplies where it aimed.
	const FVector Start = GetPawnViewLocation();
	const FVector Direction = (FVector(AimPoint) - Start).GetSafeNormal();
	if (Direction.IsNearlyZero() || Direction.ContainsNaN())
	{
		return;
	}
	LastFireTime = Now;
	--Loaded;
	const FLOItemInstance* Held = PS->GetHeldItem();
	if (FLOItemInstance* Item = Held ? PS->Inventory.Items.FindByPredicate([Held](const FLOItemInstance& I) { return I.InstanceId == Held->InstanceId; }) : nullptr)
	{
		Item->Charge = Loaded;
	}
	else
	{
		IssueLoaded = Loaded;
	}
	const float Cone = FMath::DegreesToRadians(Weapon.Spread * GetSpreadScale());
	FCollisionQueryParams Params(SCENE_QUERY_STAT(LOFire), false, this);
	Params.AddIgnoredActor(Vehicle.Get());
	FCollisionObjectQueryParams Objects(ECC_WorldStatic);
	Objects.AddObjectTypesToQuery(ECC_WorldDynamic);
	Objects.AddObjectTypesToQuery(ECC_Pawn);
	FVector Shown = Start + Direction * Weapon.Range;
	uint8 Marker = 0;
	for (int32 Pellet = 0; Pellet < Weapon.Pellets; ++Pellet)
	{
		FHitResult Hit;
		const FVector Line = FMath::VRandCone(Direction, Cone);
		if (GetWorld()->LineTraceSingleByObjectType(Hit, Start, Start + Line * Weapon.Range, Objects, Params))
		{
			Shown = Hit.ImpactPoint;
			// Half the damage is gone at full range.
			const float Damage = Weapon.Damage * FMath::Lerp(1.f, 0.5f, FMath::Square(Hit.Distance / Weapon.Range));
			if (ALOCharacter* Victim = Cast<ALOCharacter>(Hit.GetActor()))
			{
				const bool bWasDead = Victim->IsDead();
				if (Victim->TakeDamage(Damage, FPointDamageEvent(Damage, Hit, Line, UDamageType::StaticClass()), GetController(), this) > 0.f)
				{
					Marker |= 1;
					Marker |= Hit.ImpactPoint.Z > Victim->GetActorLocation().Z + 58.0 ? 2 : 0;
					Marker |= !bWasDead && Victim->IsDead() ? 4 : 0;
				}
			}
			else if (ALOVehicle* Car = Cast<ALOVehicle>(Hit.GetActor()))
			{
				Car->Hurt(PS, Damage);
			}
			else if (ALOSecurityCamera* Cam = Cast<ALOSecurityCamera>(Hit.GetActor()))
			{
				Cam->Smash(PS);
			}
			else if (ALOAmbientNpc* Npc = Cast<ALOAmbientNpc>(Hit.GetActor()))
			{
				const bool bHead = Hit.ImpactPoint.Z > Npc->GetActorLocation().Z + 150.0;
				if (Npc->Hurt(PS, Damage, bHead))
				{
					Marker |= 1 | (bHead ? 2 : 0) | (!Npc->IsAlive() ? 4 : 0);
				}
			}
			else if (ALOGuard* Guard = Cast<ALOGuard>(Hit.GetActor()); Guard && !Guard->bDown)
			{
				Guard->Hurt(PS, this, Damage);
				Marker |= 1;
				Marker |= Hit.ImpactPoint.Z > Guard->GetActorLocation().Z + 58.0 ? 2 : 0;
				Marker |= Guard->bDown ? 4 : 0;
			}
		}
	}
	MulticastShot(Start, Shown);
	if (ALOPlayerController* Mine = GetController<ALOPlayerController>(); Mine && Marker)
	{
		Mine->ClientHitMarker(Marker);
	}
	if (Loaded <= 0)
	{
		ServerReload_Implementation();
	}
}

// ---------------------------------------------------------------- Weapon in hand

void ALOCharacter::TickWeapon(ALOPlayerState* PS)
{
	const FLOItemInstance* Held = PS->GetHeldItem();
	const FString Key = Held ? Held->InstanceId.ToString() : FString::Printf(TEXT("%d%d"), int32(PS->PlayerRole), PS->RankIndex);
	if (Key != WeaponKey)
	{
		WeaponKey = Key;
		ReloadUntil = 0.0;
		IssueLoaded = PS->GetWeapon().Magazine;
	}
	if (ReloadUntil > 0.0 && GetWorld()->GetTimeSeconds() >= ReloadUntil)
	{
		ReloadUntil = 0.0;
		const FLOWeaponStats Weapon = PS->GetWeapon();
		if (!Held || Weapon.AmmoId.IsNone())
		{
			IssueLoaded = Weapon.Magazine;
		}
		else
		{
			const FGuid Id = Held->InstanceId;
			const int32 Rounds = FMath::Min(Weapon.Magazine - Held->Charge, PS->Inventory.Count(Weapon.AmmoId));
			if (Rounds > 0 && PS->Inventory.Consume(Weapon.AmmoId, Rounds))
			{
				PS->Inventory.Items.FindByPredicate([&Id](const FLOItemInstance& I) { return I.InstanceId == Id; })->Charge += Rounds;
				PS->ForceNetUpdate();
			}
			Held = PS->GetHeldItem();
		}
	}
	Loaded = Held ? Held->Charge : IssueLoaded;
}

void ALOCharacter::ServerReload_Implementation()
{
	ALOPlayerState* PS = GetPlayerState<ALOPlayerState>();
	if (!PS || bDead || Knock.bDown || ReloadUntil > 0.0 || PS->PlayerRole == ELOPlayerRole::Settler)
	{
		return;
	}
	const FLOWeaponStats Weapon = PS->GetWeapon();
	if (Loaded >= Weapon.Magazine)
	{
		return;
	}
	if (!Weapon.AmmoId.IsNone() && PS->Inventory.Count(Weapon.AmmoId) <= 0)
	{
		if (ALOPlayerController* PC = GetController<ALOPlayerController>(); PC && Loaded <= 0)
		{
			const FLOItemRow* Ammo = ULOGameSettings::FindItem(Weapon.AmmoId);
			PC->ClientNotify(FText::Format(NSLOCTEXT("LastOut", "NoAmmo", "Out of {0}."), Ammo ? Ammo->DisplayName : FText::FromName(Weapon.AmmoId)));
		}
		return;
	}
	ReloadUntil = GetWorld()->GetTimeSeconds() + FMath::Max(0.2f, Weapon.ReloadSeconds);
	MulticastReload(FMath::Max(0.2f, Weapon.ReloadSeconds));
}

void ALOCharacter::MulticastReload_Implementation(float Seconds)
{
	if (GetNetMode() != NM_DedicatedServer)
	{
		const ULOBodyComponent* Body = GetBody();
		LOSound::Reload(this, LOSound::GunFor(Body ? Body->GetWeaponName() : NAME_None), GetActorLocation(), Seconds);
	}
}

void ALOCharacter::ServerPickWeapon_Implementation(bool bWantSidearm)
{
	if (ALOPlayerState* PS = GetPlayerState<ALOPlayerState>())
	{
		PS->bSidearm = bWantSidearm;
		PS->ForceNetUpdate();
	}
}

// ---------------------------------------------------------------- Knocked down

bool ALOCharacter::KnockDown(const FVector& Velocity, ALOVehicle* By)
{
	if (!HasAuthority() || bDead || Knock.bDown || Vehicle || GetWorld()->GetTimeSeconds() < KnockFreeAt)
	{
		return false;
	}
	Interaction->CancelActive(FText::GetEmpty());
	ReloadUntil = 0.0;
	if (ALOPlayerState* PS = GetPlayerState<ALOPlayerState>())
	{
		PS->MaskReadyTime = 0.0;
	}
	Knock.bDown = true;
	Knock.Velocity = Velocity;
	Knock.Vehicle = By;
	OnRep_Knock();
	LaunchCharacter(Velocity, true, true);
	ForceNetUpdate();
	FTimerHandle Handle;
	GetWorldTimerManager().SetTimer(Handle, this, &ALOCharacter::GetUp, FMath::Max(0.5f, ULOGameSettings::Get().KnockSeconds), false);
	return true;
}

void ALOCharacter::GetUp()
{
	if (!bDead)
	{
		Knock.bDown = false;
		KnockFreeAt = GetWorld()->GetTimeSeconds() + 2.0;
		OnRep_Knock();
		ForceNetUpdate();
	}
}

void ALOCharacter::OnRep_Knock()
{
	if (Knock.bDown)
	{
		GetCharacterMovement()->MaxWalkSpeed = 0.f;
		SetPassThrough(Knock.Vehicle);
		StartRagdoll(Knock.Velocity);
	}
	else if (!bDead)
	{
		GetCharacterMovement()->MaxWalkSpeed = WalkSpeed;
		StopRagdoll();
	}
}

void ALOCharacter::SetPassThrough(ALOVehicle* Car)
{
	if (ALOVehicle* Old = PassThrough.Get())
	{
		Old->Mesh->IgnoreActorWhenMoving(this, false);
		GetCapsuleComponent()->IgnoreActorWhenMoving(Old, false);
	}
	PassThrough = Car;
	if (Car)
	{
		Car->Mesh->IgnoreActorWhenMoving(this, true);
		GetCapsuleComponent()->IgnoreActorWhenMoving(Car, true);
	}
}

void ALOCharacter::StartRagdoll(const FVector& Velocity)
{
	USkeletalMeshComponent* Body = GetMesh();
	if (bRagdoll || GetNetMode() == NM_DedicatedServer || !Body->GetPhysicsAsset())
	{
		return;
	}
	bRagdoll = true;
	Body->SetCollisionProfileName(TEXT("Ragdoll"));
	Body->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
	Body->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
	Body->SetAllBodiesSimulatePhysics(true);
	Body->SetSimulatePhysics(true);
	Body->WakeAllRigidBodies();
	Body->SetAllPhysicsLinearVelocity(Velocity);
	Body->SetAllPhysicsAngularVelocityInDegrees(FVector::CrossProduct(FVector::UpVector, Velocity).GetSafeNormal() * FMath::Min(400.0, Velocity.Size() * 0.4));
}

void ALOCharacter::StopRagdoll()
{
	if (!bRagdoll)
	{
		return;
	}
	bRagdoll = false;
	USkeletalMeshComponent* Body = GetMesh();
	Body->SetSimulatePhysics(false);
	Body->SetAllBodiesSimulatePhysics(false);
	Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Body->AttachToComponent(GetCapsuleComponent(), FAttachmentTransformRules::SnapToTargetNotIncludingScale);
	Body->SetRelativeLocationAndRotation(GetBaseTranslationOffset(), GetBaseRotationOffset());
}

void ALOCharacter::MulticastShot_Implementation(FVector_NetQuantize From, FVector_NetQuantize To)
{
	ShowShot(this, GetBody(), From, To);
}

void ALOCharacter::ShowShot(AActor* Shooter, ULOBodyComponent* Body, const FVector& From, const FVector& To)
{
	if (!Shooter || Shooter->GetNetMode() == NM_DedicatedServer)
	{
		return;
	}
	if (Body)
	{
		Body->Kick();
	}
	const FVector Start = Body ? Body->GetMuzzle() : FVector(From);
	const FVector Line = To - Start;
	// Short-lived tracer and flash. They belong to the pawn, so nothing is left behind.
	static const TSoftObjectPtr<UStaticMesh> Shape(FSoftObjectPath(TEXT("/Engine/BasicShapes/Cylinder.Cylinder")));
	static const TSoftObjectPtr<UMaterialInterface> Glow(FSoftObjectPath(TEXT("/Game/LastOut/Materials/MI_LO_GlowWarm.MI_LO_GlowWarm")));
	UStaticMeshComponent* Tracer = NewObject<UStaticMeshComponent>(Shooter);
	Tracer->SetStaticMesh(Shape.LoadSynchronous());
	Tracer->SetMaterial(0, Glow.LoadSynchronous());
	Tracer->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Tracer->SetCastShadow(false);
	Tracer->RegisterComponent();
	Tracer->SetWorldTransform(FTransform(FRotationMatrix::MakeFromZ(Line).ToQuat(), Start + Line * 0.5, FVector(0.012, 0.012, Line.Size() / 100.0)));
	const LOSound::FGun Gun = LOSound::GunFor(Body ? Body->GetWeaponName() : NAME_None);
	// Muzzle flash from the effects pack: none through a suppressor, a bigger bloom on long guns.
	if (!Gun.bQuiet)
	{
		static const TCHAR* const Flashes[] = {
			TEXT("/Game/NW_MuzzleFX/Particle_FX/FXS_Pistol_MuzzleFlash.FXS_Pistol_MuzzleFlash"), TEXT("/Game/NW_MuzzleFX/Particle_FX/FXS_Pistol_MuzzleFlash.FXS_Pistol_MuzzleFlash"),
			TEXT("/Game/NW_MuzzleFX/Particle_FX/FXS_NS_MuzzleFlash_04.FXS_NS_MuzzleFlash_04"), TEXT("/Game/NW_MuzzleFX/Particle_FX/FXS_NS_MuzzleFlash_02.FXS_NS_MuzzleFlash_02"),
			TEXT("/Game/NW_MuzzleFX/Particle_FX/FXS_NS_MuzzleFlash_02.FXS_NS_MuzzleFlash_02") };
		if (UNiagaraSystem* System = LoadObject<UNiagaraSystem>(nullptr, Flashes[uint8(Gun.Kind)], nullptr, LOAD_NoWarn | LOAD_Quiet))
		{
			UNiagaraFunctionLibrary::SpawnSystemAtLocation(Shooter->GetWorld(), System, Start, Line.Rotation(), FVector(Gun.Kind == LOSound::EGun::Pistol ? 0.5f : 0.7f), true, true, ENCPoolMethod::AutoRelease);
		}
	}
	LOSound::Shot(Shooter, Gun, Start);
	LOSound::Impact(Shooter, Start, To);
	UPointLightComponent* Flash = NewObject<UPointLightComponent>(Shooter);
	Flash->SetIntensityUnits(ELightUnits::Candelas);
	Flash->SetIntensity(45.f);
	Flash->SetLightColor(FLinearColor(1.f, 0.7f, 0.35f));
	Flash->SetAttenuationRadius(550.f);
	Flash->SetCastShadows(false);
	Flash->RegisterComponent();
	Flash->SetWorldLocation(Start);
	FTimerHandle Handle;
	Shooter->GetWorldTimerManager().SetTimer(Handle, FTimerDelegate::CreateWeakLambda(Shooter, [Tracer, Flash]()
	{
		Tracer->DestroyComponent();
		Flash->DestroyComponent();
	}), 0.05f, false);
}

float ALOCharacter::TakeDamage(float Damage, const FDamageEvent& Event, AController* Instigating, AActor* Causer)
{
	if (!HasAuthority() || bDead || Damage <= 0.f)
	{
		return 0.f;
	}
	const ALOPlayerState* Attacker = Instigating ? Instigating->GetPlayerState<ALOPlayerState>() : nullptr;
	// Guards follow their own rules: they only hurt players they would open fire on.
	if (const ALOGuard* Guard = Cast<ALOGuard>(Causer))
	{
		if (!Guard->IsHostile(this))
		{
			return 0.f;
		}
	}
	else if (!ALOGameMode::CanDamage(Attacker, GetPlayerState<ALOPlayerState>()))
	{
		return 0.f;
	}
	if (Attacker)
	{
		LastAttacker = Instigating->GetPlayerState<ALOPlayerState>();
	}
	ALOPlayerState* Mine = GetPlayerState<ALOPlayerState>();
	float Left = Damage;
	auto Soak = [&](ELOGearSlot Slot, float Share)
	{
		FLOItemInstance* Piece = Mine->PlayerRole == ELOPlayerRole::Bluefor ? nullptr : Mine->Inventory.Worn(Slot);
		if (!Piece || Piece->Charge <= 0)
		{
			return false;
		}
		const int32 Taken = FMath::Min(Piece->Charge, FMath::CeilToInt32(Left * Share));
		Piece->Charge -= Taken;
		Left = FMath::Max(0.f, Left - Taken);
		Mine->ForceNetUpdate();
		return true;
	};
	const bool bHead = Event.IsOfType(FPointDamageEvent::ClassID) && static_cast<const FPointDamageEvent&>(Event).HitInfo.ImpactPoint.Z > GetActorLocation().Z + 58.0 && !Vehicle;
	if (bHead && !Soak(ELOGearSlot::Helmet, 0.6f))
	{
		Left *= ULOGameSettings::Get().HeadshotScale;
	}
	const float Soaked = FMath::Min(Armor, Left);
	Armor -= Soaked;
	Left -= Soaked;
	if (!bHead)
	{
		Soak(ELOGearSlot::Armor, 0.7f);
	}
	Health = FMath::Max(0.f, Health - Left);
	if (Health <= 0.f)
	{
		Die();
	}
	return Damage;
}

void ALOCharacter::Heal(float Amount)
{
	if (HasAuthority() && !bDead)
	{
		Health = FMath::Clamp(Health + Amount, 0.f, GetMaxHealth());
	}
}

float ALOCharacter::GetMaxHealth() const
{
	const ALOPlayerState* PS = GetPlayerState<ALOPlayerState>();
	return PS ? PS->GetMaxHealth() : MaxHealth;
}

void ALOCharacter::ServerToggleSurrender_Implementation()
{
	const ALOPlayerState* PS = GetPlayerState<ALOPlayerState>();
	if (!bDead && PS && PS->PlayerRole == ELOPlayerRole::Raider)
	{
		bSurrendered = !bSurrendered;
		Interaction->CancelActive(FText::GetEmpty());
		ForceNetUpdate();
	}
}

FText ALOCharacter::GetInteractPrompt(const ALOCharacter* User) const
{
	return NSLOCTEXT("LastOut", "Arrest", "Arrest");
}

bool ALOCharacter::CanInteract(const ALOCharacter* User, FText& OutReason) const
{
	const ALOPlayerState* Officer = User ? User->GetPlayerState<ALOPlayerState>() : nullptr;
	const ALOPlayerState* Suspect = GetPlayerState<ALOPlayerState>();
	if (!Officer || !Suspect || bDead || Officer->PlayerRole != ELOPlayerRole::Bluefor || Suspect->PlayerRole != ELOPlayerRole::Raider)
	{
		return false;
	}
	// Zones are only known to the server. The same rule that allows a shot allows an arrest.
	if (HasAuthority() && !ALOGameMode::CanDamage(Officer, Suspect))
	{
		OutReason = NSLOCTEXT("LastOut", "ArrestZone", "No grounds for an arrest here.");
		return false;
	}
	OutReason = NSLOCTEXT("LastOut", "ArrestFighting", "Still fighting. Wear them down or make them surrender.");
	return bSurrendered || Health <= GetMaxHealth() * ULOGameSettings::Get().ArrestHealthShare;
}

float ALOCharacter::GetInteractSeconds() const { return ULOGameSettings::Get().ArrestSeconds; }

void ALOCharacter::OnInteractCompleted(ALOCharacter* User)
{
	if (ALOPlayerController* PC = User->GetController<ALOPlayerController>())
	{
		GetWorld()->GetAuthGameMode<ALOGameMode>()->Arrest(PC, this);
	}
}

void ALOCharacter::Detain()
{
	bDetained = true;
	bDead = true;
	Interaction->CancelActive(FText::GetEmpty());
	OnRep_Dead();
	ForceNetUpdate();
}

void ALOCharacter::Kill()
{
	if (HasAuthority() && !bDead)
	{
		Health = 0.f;
		Die();
	}
}

void ALOCharacter::FellOutOfWorld(const UDamageType& DamageType)
{
	// Go through normal death so inventory rules apply. The pawn is removed at respawn.
	Kill();
}

void ALOCharacter::Die()
{
	// bDead guards this: a death is processed exactly once.
	bDead = true;
	if (Vehicle)
	{
		Vehicle->Leave(this);
	}
	Interaction->CancelActive(FText::GetEmpty());
	OnRep_Dead();
	ForceNetUpdate();
	if (ALOGameMode* GameMode = GetWorld()->GetAuthGameMode<ALOGameMode>())
	{
		GameMode->HandleDeath(this);
	}
}

void ALOCharacter::OnRep_Dead()
{
	if (bDead)
	{
		GetCharacterMovement()->DisableMovement();
		GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		// Detained bodies stay in view, kneeling in cuffs, until the pawn is removed.
		if (!bDetained)
		{
			StartRagdoll(GetVelocity() * 0.8 - GetActorForwardVector() * 120.0);
		}
	}
}
