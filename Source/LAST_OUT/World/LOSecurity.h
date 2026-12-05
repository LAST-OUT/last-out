// LAST OUT - alarm panels, security cameras and the fence.
#pragma once

#include "CoreMinimal.h"
#include "World/LOWorldActors.h"
#include "LOSecurity.generated.h"

class ALOPlayerState;
class USpotLightComponent;

/** Cut it while masked and raids nearby start silently. BLUEFOR can put it back on. */
UCLASS()
class LAST_OUT_API ALOAlarmPanel : public ALOInteractableActor
{
	GENERATED_BODY()

public:
	ALOAlarmPanel();
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& Out) const override;

	virtual FText GetInteractPrompt(const ALOCharacter* User) const override;
	virtual bool CanInteract(const ALOCharacter* User, FText& OutReason) const override;
	virtual float GetInteractSeconds() const override { return 5.f; }
	virtual void OnInteractCompleted(ALOCharacter* User) override;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Last Out") float Radius = 2600.f;
	UPROPERTY(ReplicatedUsing = OnRep_Cut, BlueprintReadOnly, Category = "Last Out") bool bCut = false;

	/** True when the closest panel covering this spot is cut. */
	static bool IsCutAt(const UWorld* World, const FVector& Location);

private:
	UFUNCTION() void OnRep_Cut();
	void SetCut(bool bNewCut);
	FTimerHandle RestoreTimer;
};

/** Sweeps left and right. Reports masks it can see. Shoot it or cut the alarm. Faces +X. */
UCLASS()
class LAST_OUT_API ALOSecurityCamera : public AActor
{
	GENERATED_BODY()

public:
	ALOSecurityCamera();
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& Out) const override;
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	void Smash(ALOPlayerState* By);

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Last Out") TObjectPtr<UStaticMeshComponent> Mount;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Last Out") TObjectPtr<UStaticMeshComponent> Head;
	/** Drawn instead of the plain head shape when it loads. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Last Out") TObjectPtr<UStaticMeshComponent> Art;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Last Out") TSoftObjectPtr<class UStaticMesh> ArtMesh;
	virtual void OnConstruction(const FTransform& Transform) override;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Last Out") TObjectPtr<USpotLightComponent> Beam;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Last Out") float Range = 1700.f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Last Out") float SweepDegrees = 45.f;
	UPROPERTY(ReplicatedUsing = OnRep_Broken, BlueprintReadOnly, Category = "Last Out") bool bBroken = false;

private:
	UFUNCTION() void OnRep_Broken();
	void Scan();
	TMap<TWeakObjectPtr<ALOPlayerState>, double> LastReports;
	FTimerHandle RepairTimer;
	double NextScan = 0.0;
};

/** Buys unsecured goods on the spot. Better prices the hotter you are. */
UCLASS()
class LAST_OUT_API ALOFence : public ALOInteractableActor
{
	GENERATED_BODY()

public:
	ALOFence();
	virtual FText GetInteractPrompt(const ALOCharacter* User) const override;
	virtual bool CanInteract(const ALOCharacter* User, FText& OutReason) const override;
	virtual void OnInteractCompleted(ALOCharacter* User) override;
};
