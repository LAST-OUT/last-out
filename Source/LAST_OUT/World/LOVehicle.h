// LAST OUT - drivable vehicles with seats and a trunk. Simulated on the server, smoothed on clients.
#pragma once

#include "CoreMinimal.h"
#include "World/LOWorldActors.h"
#include "LOVehicle.generated.h"

class ALOPlayerState;

UCLASS()
class LAST_OUT_API ALOVehicle : public ALOInteractableActor
{
	GENERATED_BODY()

public:
	ALOVehicle();
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& Out) const override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void PostNetReceiveLocationAndRotation() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

	virtual FText GetInteractPrompt(const ALOCharacter* User) const override;
	virtual bool CanInteract(const ALOCharacter* User, FText& OutReason) const override;
	virtual float GetInteractRange() const override { return 220.f; }
	virtual void OnInteractCompleted(ALOCharacter* User) override;

	/** Server. */
	void Setup(FName InKind, ALOPlayerState* For);
	void SetDriveInput(const ALOCharacter* From, float InThrottle, float InSteer);
	void Leave(ALOCharacter* Rider);
	void Hurt(const ALOPlayerState* By, float Damage);

	bool IsDriver(const ALOCharacter* Who) const { return Who && Seats.Num() > 0 && Seats[0] == Who; }
	/** Local space. Seat 0 drives. */
	FVector GetSeatOffset(int32 Seat) const;
	float GetSpeed() const { return Speed; }
	/** Server: lost hitting something soft. */
	void SlowDown(float Share) { Speed *= 1.f - Share; }
	/** Server: shredded tyres. Top speed drops to a crawl for this long. */
	void Puncture(float Seconds);
	bool IsFlat() const { return bFlat; }

	UPROPERTY(ReplicatedUsing = OnRep_Kind, BlueprintReadOnly, Category = "Last Out") FName Kind;
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Last Out") FString OwnerName;
	/** Operation Board livery the owner had on show when it was taken out (LiveryIngot paints it gold). */
	UPROPERTY(ReplicatedUsing = OnRep_Kind, BlueprintReadOnly, Category = "Last Out") FName Livery;
	/** Pictures and tests: repaint now. */
	void SetLivery(FName InLivery) { Livery = InLivery; OnRep_Kind(); }
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Last Out") float Health = 400.f;
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Last Out") TArray<TObjectPtr<ALOCharacter>> Seats;
	/** Unsecured goods only. */
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Last Out") FLOInventoryData Trunk;
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Last Out") float Speed = 0.f;
	/** Tyres shredded by a spike strip. */
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Last Out") bool bFlat = false;

	/** Server: whoever drove last. Extracting near the vehicle takes the trunk along for them. */
	TWeakObjectPtr<ALOPlayerState> LastDriver;

private:
	UFUNCTION() void OnRep_Kind();
	void Simulate(float DeltaSeconds);

	UPROPERTY(VisibleAnywhere, Category = "Last Out") TArray<TObjectPtr<UStaticMeshComponent>> Wheels;
	UPROPERTY(VisibleAnywhere, Category = "Last Out") TObjectPtr<class UAudioComponent> Engine;
	double FlatUntil = 0.0;
	float Throttle = 0.f;
	float Steer = 0.f;
	float FallSpeed = 0.f;
	double LastInputTime = 0.0;
	float WheelSpin = 0.f;
	float WheelRadius = 38.f;
	FVector TargetLocation = FVector::ZeroVector;
	FQuat TargetRotation = FQuat::Identity;
	bool bHasTarget = false;
};

/** Rents a free vehicle and calls the ones you own. Local +X must be open road. */
UCLASS()
class LAST_OUT_API ALOMotorPool : public ALOInteractableActor
{
	GENERATED_BODY()

public:
	ALOMotorPool();
	virtual FText GetInteractPrompt(const ALOCharacter* User) const override;
	virtual bool CanInteract(const ALOCharacter* User, FText& OutReason) const override;
	virtual void OnInteractCompleted(ALOCharacter* User) override;
};
