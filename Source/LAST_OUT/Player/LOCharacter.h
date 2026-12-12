// LAST OUT - player pawn. The visible body is a ULOBodyComponent in place of the default character mesh.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Interaction/LOInteraction.h"
#include "LOCharacter.generated.h"

class UCameraComponent;
class ALOPlayerState;
class ULOInteractionComponent;
class ULOBodyComponent;
class USpringArmComponent;

/** Knocked off their feet. Clients show it as a ragdoll. */
USTRUCT()
struct FLOKnock
{
	GENERATED_BODY()

	UPROPERTY() bool bDown = false;
	UPROPERTY() FVector_NetQuantize Velocity = FVector::ZeroVector;
	/** Passes over them instead of stopping dead. */
	UPROPERTY() TObjectPtr<class ALOVehicle> Vehicle;
};

UCLASS()
class LAST_OUT_API ALOCharacter : public ACharacter, public ILOInteractable
{
	GENERATED_BODY()

public:
	ALOCharacter(const FObjectInitializer& Initializer);

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& Out) const override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void OnRep_PlayerState() override;
	virtual void PossessedBy(AController* NewController) override;
	virtual void OnMovementModeChanged(EMovementMode PrevMovementMode, uint8 PreviousCustomMode) override;
	virtual float TakeDamage(float Damage, const FDamageEvent& Event, AController* Instigating, AActor* Causer) override;
	virtual void FellOutOfWorld(const UDamageType& DamageType) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Last Out") TObjectPtr<ULOInteractionComponent> Interaction;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Last Out") TObjectPtr<USpringArmComponent> Boom;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Last Out") TObjectPtr<UCameraComponent> Camera;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Last Out") float Health = 100.f;
	/** Soaks damage before health. From a plate set. */
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Last Out") float Armor = 0.f;
	/** Owner: rounds ready to fire, and when the current reload is done (server time, 0 = not reloading). */
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Last Out") int32 Loaded = 0;
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Last Out") double ReloadUntil = 0.0;
	UFUNCTION(Server, Reliable) void ServerReload();
	UFUNCTION(Server, Reliable) void ServerPickWeapon(bool bWantSidearm);

	UPROPERTY(ReplicatedUsing = OnRep_Knock) FLOKnock Knock;
	bool IsDown() const { return Knock.bDown; }
	bool IsRagdoll() const { return bRagdoll; }
	/** Server. False when they cannot be knocked down right now. */
	bool KnockDown(const FVector& Velocity, ALOVehicle* By);
	virtual bool CanJumpInternal_Implementation() const override { return !Knock.bDown && Super::CanJumpInternal_Implementation(); }
	/** In the water jump stops a dive and lets the swimmer float back up. */
	virtual void Jump() override;

	/** Seconds of air left under water. Refills at the surface; at zero the swimmer drowns slowly. */
	static constexpr float MaxBreath = 20.f;
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Last Out") float Breath = MaxBreath;
	bool IsSwimming() const;
	/** True when the eyes are under the sea surface. */
	bool IsUnderWater() const;

	TWeakObjectPtr<ALOPlayerState> LastAttacker;
	UPROPERTY(ReplicatedUsing = OnRep_Dead, BlueprintReadOnly, Category = "Last Out") bool bDead = false;

	/** Taken into custody: the pawn is gone rather than lying there. */
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Last Out") bool bDetained = false;
	/** Hands are busy with an interaction. Everyone can see it. */
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Last Out") bool bWorking = false;
	/** ELOGesture being shown; cleared by the server after a moment. */
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Last Out") uint8 Gesture = 0;
	UFUNCTION(Server, Reliable) void ServerGesture(uint8 Which);
	ULOBodyComponent* GetBody() const;
	/** Local time of this client's last shot, for crosshair bloom. */
	double GetLastShotTime() const { return LastLocalFireTime; }
	virtual void Landed(const FHitResult& Hit) override;

	UFUNCTION(BlueprintPure, Category = "Last Out") bool IsDead() const { return bDead; }

	/** Applies clothes, mask and weapon for the current role. The event is for extra Blueprint dressing. */
	void RefreshLook();
	UFUNCTION(BlueprintImplementableEvent, Category = "Last Out") void OnLookChanged();

	void SetSprinting(bool bSprint);
	void TryFire(const FVector& AimPoint);

	/** Right mouse: over-the-shoulder aim. The owner sets it locally; the server learns it for the shot spread. */
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Last Out") bool bAiming = false;
	/** First person down the gun's sights (the gun mesh's "Sight" socket). Only while aiming. */
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Last Out") bool bSights = false;
	bool IsAiming() const { return bAiming; }
	bool IsUsingSights() const { return bSights; }
	/** Multiplies the weapon's spread for movement, crouch, aim and sights. The server's shot and the HUD cone use it. */
	float GetSpreadScale() const;
	/** Sprinting or off the ground (riders excepted): the gun is down and cannot fire. */
	bool CanShootNow() const;
	bool IsSprinting() const;
	void SetAim(bool bAim);
	void ToggleSights();
	void ToggleCrouch();
	/** Field of view from the player's settings; aiming narrows it from here. */
	void SetBaseFov(float Fov) { BaseFov = Fov; }
	/** Client: tracer, muzzle flash and sound of one shot from this shooter's gun. Players and guards use it. */
	static void ShowShot(AActor* Shooter, ULOBodyComponent* Body, const FVector& From, const FVector& To);
	/** Socket on each gun mesh: the eye point for aiming down the sights. */
	static const FName SightSocket;
	/** Down the sights, how far the gun's sight point sits straight in front of the eye: a sidearm is held out at arm's
	 *  length, a long gun is shouldered close to the cheek. */
	float GetSightAhead() const;
	/** The sight point of the gun in hand, in gun mesh space: its Sight socket, else the item row's SightOffset, else
	 *  just over the top of the gun towards the back. Zero without a gun. */
	FVector GetSightPoint(const TCHAR** OutFrom = nullptr) const;

	UPROPERTY(ReplicatedUsing = OnRep_Vehicle, BlueprintReadOnly, Category = "Last Out") TObjectPtr<class ALOVehicle> Vehicle;
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Last Out") uint8 VehicleSeat = 0;
	/** Server. Null gets out. */
	void SetVehicle(ALOVehicle* NewVehicle, int32 Seat);
	UFUNCTION(Server, Reliable) void ServerLeaveVehicle();
	UFUNCTION(Server, Unreliable) void ServerDrive(float Throttle, float Steer);

	/** Hands up. Cannot shoot, and any officer can make the arrest. */
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Last Out") bool bSurrendered = false;
	UFUNCTION(Server, Reliable) void ServerToggleSurrender();

	// Being arrested is an interaction on this character.
	virtual FText GetInteractPrompt(const ALOCharacter* User) const override;
	virtual bool CanInteract(const ALOCharacter* User, FText& OutReason) const override;
	virtual float GetInteractSeconds() const override;
	virtual void OnInteractCompleted(ALOCharacter* User) override;
	/** Server: taken into custody. Not a death, so nothing is dropped. */
	void Detain();

	/** Without rank gear. */
	static constexpr float MaxHealth = 100.f;
	float GetMaxHealth() const;
	/** Server. */
	void Heal(float Amount);

	/** Server: applies damage that ignores zone rules (falling out of the world, test hooks). */
	void Kill();

private:
	UFUNCTION(Server, Reliable) void ServerSetSprinting(bool bSprint);
	UFUNCTION(Server, Reliable) void ServerSetAim(bool bAim, bool bSightsOn);
	bool CanAim() const;
	void ApplySpeed();
	void TickBreath(float DeltaSeconds);
	void TickCamera(float DeltaSeconds);
	bool bSprintHeld = false;
	float SightsBlend = 0.f;
	/** The gun was held up to the eye last frame (the log notes each time it goes up). */
	bool bGunAtEye = false;
	float BaseFov = 90.f;
	UFUNCTION(Server, Reliable) void ServerFire(FVector_NetQuantize AimPoint);
	UFUNCTION(NetMulticast, Unreliable) void MulticastShot(FVector_NetQuantize From, FVector_NetQuantize To);
	UFUNCTION(NetMulticast, Unreliable) void MulticastReload(float Seconds);
	void ClearGesture();
	FTimerHandle GestureTimer;
	FName ShownGun;
	UFUNCTION() void OnRep_Vehicle();
	UFUNCTION() void OnRep_Dead();
	void Die();
	UFUNCTION() void OnRep_Knock();
	void GetUp();
	void StartRagdoll(const FVector& Velocity);
	void StopRagdoll();
	void TickWeapon(ALOPlayerState* PS);
	void SetPassThrough(ALOVehicle* Car);

	bool bRagdoll = false;
	double KnockFreeAt = 0.0;
	TWeakObjectPtr<ALOVehicle> PassThrough;
	/** Server: rounds in a weapon that is not an item. */
	int32 IssueLoaded = 0;
	FString WeaponKey;

	void TickLook();
	bool bWasRiding = false;
	float StepDistance = 0.f;

	double LastFireTime = -100.0;
	double LastLocalFireTime = -100.0;
};
