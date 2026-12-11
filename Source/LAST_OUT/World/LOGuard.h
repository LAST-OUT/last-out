// LAST OUT - armed guards at the vault rooms and the military outpost. Run by the server: they walk a beat, spot
// masked Raiders, shoot and raise the alarm. Settlers and BLUEFOR are left alone unless they shoot a guard first.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "LOGuard.generated.h"

class ALOCharacter;
class ALOPlayerState;
class ULOBodyComponent;

UCLASS()
class LAST_OUT_API ALOGuard : public ACharacter
{
	GENERATED_BODY()

public:
	ALOGuard(const FObjectInitializer& Initializer);
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& Out) const override;
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	/** Where they stand guard, for the alarm ("Bunker vault", "Command Key gate"). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Last Out") FText Post;
	/** Beat to walk, relative to where the guard is placed (which is the first point). Empty: stands and looks round. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Last Out", meta = (MakeEditWidget)) TArray<FVector> Route;
	/** The alarm this guard raises is heard by the whole server (vaults). Otherwise only nearby. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Last Out") bool bMajorPost = false;
	/** Objective row whose loot drops when the guard goes down. None drops nothing. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Last Out") FName LootId;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Last Out") float SightRange = 2400.f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Last Out") float Damage = 12.f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Last Out") float ShotInterval = 0.55f;
	/** Degrees. Wider at a running target. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Last Out") float Spread = 3.f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Last Out") float MaxHealth = 150.f;
	/** How far from the post they will chase. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Last Out") float Leash = 1800.f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Last Out") float RespawnSeconds = 300.f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Last Out") FName Weapon = TEXT("/Game/Weapons/Rifle/Meshes/SM_Rifle.SM_Rifle");

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Last Out") float Health = 150.f;
	UPROPERTY(ReplicatedUsing = OnRep_Down, BlueprintReadOnly, Category = "Last Out") bool bDown = false;
	/** Who they are aiming at, for the pose. */
	UPROPERTY(Replicated) TObjectPtr<ALOCharacter> Target;

	/** Server: a player's shot hit them. */
	void Hurt(ALOPlayerState* By, ALOCharacter* Shooter, float Amount);
	/** Would this guard open fire on them? */
	bool IsHostile(const ALOCharacter* Who) const;
	ULOBodyComponent* GetBody() const;

private:
	UFUNCTION(NetMulticast, Unreliable) void MulticastShot(FVector_NetQuantize From, FVector_NetQuantize To);
	UFUNCTION() void OnRep_Down();
	void Scan();
	void Fight(float DeltaSeconds);
	void Patrol(float DeltaSeconds);
	void WalkTo(const FVector& Point, float Speed);
	void TurnTo(const FVector& Point, float DeltaSeconds);
	bool CanSee(const ALOCharacter* Who) const;
	void Shoot();
	void RaiseAlarm(ALOPlayerState* By);
	void GoDown(ALOPlayerState* By);
	void Respawn();
	void TickLook();

	FTransform Home;
	TArray<FVector> Beat;
	int32 BeatIndex = 0;
	double PauseUntil = 0.0;
	double NextScan = 0.0;
	double NextShot = 0.0;
	double LastSeen = -100.0;
	double LastAlarm = -100.0;
	FVector LastSeenAt = FVector::ZeroVector;
	/** Players who shot at a guard, until the time given. Guards fire on them whatever they wear. */
	TMap<TWeakObjectPtr<ALOPlayerState>, double> Grudges;
	FTimerHandle RespawnTimer;
};

/** The bell of an alarm going off at a building. Spawned by ALOGameMode::SoundAlarm; gone when the alarm ends. */
UCLASS(NotPlaceable)
class LAST_OUT_API ALOAlarmBell : public AActor
{
	GENERATED_BODY()

public:
	ALOAlarmBell();
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& Out) const override;
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

	/** Heard across the city instead of the block. */
	UPROPERTY(Replicated) bool bMajor = false;

	/** Point lights with this actor tag (Tools/lo_isle_outpost.py beacon()) flash red while a bell rings near them. */
	static const FName BeaconTag;
	/** How far a bell's beacons reach; also how far the bell replicates. Covers the whole outpost from any guard. */
	static constexpr double BeaconReach = 20000.0;

private:
	UPROPERTY(Transient) TObjectPtr<class UAudioComponent> Sound;

	/** The beacon lights this bell drives; their own colour is kept in LOGuard.cpp until the last bell near them stops. */
	TArray<TWeakObjectPtr<class UPointLightComponent>> Beacons;
};
