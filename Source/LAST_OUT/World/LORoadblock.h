// LAST OUT - leaving the city by road, and BLUEFOR checkpoints that try to stop it.
#pragma once

#include "CoreMinimal.h"
#include "World/LOWorldActors.h"
#include "LORoadblock.generated.h"

class ALOVehicle;

/** Placed by an officer on duty from the issue kit. A barrier stops vehicles (and breaks when rammed hard);
 *  a spike strip shreds the tyres of any vehicle that rolls over it. Officers pick them back up; a Raider can
 *  drag a spike strip off the road. Both go away on their own after a while. */
UCLASS()
class LAST_OUT_API ALORoadblock : public ALOInteractableActor
{
	GENERATED_BODY()

public:
	ALORoadblock();
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& Out) const override;
	virtual void Tick(float DeltaSeconds) override;

	virtual FText GetInteractPrompt(const ALOCharacter* User) const override;
	virtual bool CanInteract(const ALOCharacter* User, FText& OutReason) const override;
	virtual float GetInteractSeconds() const override { return 2.f; }
	virtual float GetInteractSecondsFor(const ALOCharacter* User) const override;
	virtual void OnInteractCompleted(ALOCharacter* User) override;

	/** Server: a kit item becomes a roadblock in front of the officer. False (with a reason) when there is no room. */
	static bool Place(ALOCharacter* Officer, FName ItemId, FText& OutReason);
	static bool IsKit(FName ItemId) { return ItemId == TEXT("Roadblock") || ItemId == TEXT("SpikeStrip"); }

	/** Server: a vehicle drove into the barrier at this speed. */
	void Rammed(ALOVehicle* By, float Impact);
	/** Pictures: turn a fresh barrier into a spike strip. */
	void SetSpikes() { bSpikes = true; OnRep_Kind(); }

	UPROPERTY(ReplicatedUsing = OnRep_Kind, BlueprintReadOnly, Category = "Last Out") bool bSpikes = false;
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Last Out") float Health = 100.f;
	/** Server: the officer who placed it. */
	TWeakObjectPtr<ALOPlayerState> PlacedBy;

	static constexpr float LifeSeconds = 300.f;
	static constexpr float FlatSeconds = 30.f;

private:
	UFUNCTION() void OnRep_Kind();
	/** Server: vehicles already punctured by this strip. */
	TSet<TWeakObjectPtr<ALOVehicle>> Punctured;
};

/** A line across the causeway. Crossing it ends the visit: Raiders extract (with the trunk of a car they drove),
 *  Settlers get the travel map, officers on duty are sent back to their post. */
UCLASS()
class LAST_OUT_API ALOExitLine : public AActor
{
	GENERATED_BODY()

public:
	ALOExitLine();
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& Out) const override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Last Out") TObjectPtr<UBoxComponent> Box;
	/** Shown on the map and compass. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Last Out") FText ExitName;
	/** One of the map's random exits: each server opens 1 or 2 of them when it starts, for its whole life. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Last Out") bool bRandom = false;
	/** Actors carrying this tag are the exit's gantry and signs: hidden while the exit is shut. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Last Out") FName ArtTag;
	UPROPERTY(ReplicatedUsing = OnRep_Open, BlueprintReadOnly, Category = "Last Out") bool bOpen = true;

	/** On or right beside an open exit line: travel works from here as from a travel terminal. */
	static bool IsNear(const UWorld* World, const FVector& Location);

private:
	UFUNCTION() void OnRep_Open();
	/** Server: picks this server's random exits once, for every line in the world. */
	static void ChooseRandomExits(UWorld* World);
	/** Server: who was inside last check, so a Settler gets the map once per crossing. */
	TSet<TWeakObjectPtr<ALOCharacter>> Inside;
	float Wait = 0.f;
};
