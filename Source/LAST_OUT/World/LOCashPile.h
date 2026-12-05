// LAST OUT - sales pay out in cash you have to pick up.
#pragma once

#include "CoreMinimal.h"
#include "World/LOWorldActors.h"
#include "LOCashPile.generated.h"

/** Banded cash on the ground in front of whoever just sold something (fence or market). The seller takes it in
 *  1.5 s. Until then it is a target: a masked Raider can grab it (3 s, and it adds heat), an officer on duty can
 *  seize it as evidence (3 s, the money is gone). Protected Settlers cannot touch someone else's cash. */
UCLASS()
class LAST_OUT_API ALOCashPile : public ALOInteractableActor
{
	GENERATED_BODY()

public:
	ALOCashPile();
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& Out) const override;
	virtual void BeginPlay() override;
	/** The pile's look by amount: a loose stack up to 1,000, one brick up to 10,000, two up to 20,000, five above. */
	static const TCHAR* ArtFor(int64 Amount);

	virtual FText GetInteractPrompt(const ALOCharacter* User) const override;
	virtual bool CanInteract(const ALOCharacter* User, FText& OutReason) const override;
	virtual float GetInteractSeconds() const override { return 1.5f; }
	virtual float GetInteractSecondsFor(const ALOCharacter* User) const override;
	virtual void OnInteractCompleted(ALOCharacter* User) override;

	/** Server: puts the payout on the ground just in front of the seller. */
	static ALOCashPile* Drop(ALOCharacter* Seller, int64 Amount);

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Last Out") int64 Amount = 0;
	/** Player key of the seller. */
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Last Out") FString SellerName;

private:
	bool IsSeller(const ALOCharacter* User) const;
};

/** A place the Fence may set up. Each server process picks FenceSpots of these at random when it starts (owner
 *  decision: sell points are not fixed, so they are harder to camp). Placed by the map build; invisible in play. */
UCLASS()
class LAST_OUT_API ALOSellSpot : public AActor
{
	GENERATED_BODY()

public:
	ALOSellSpot();

	/** Server, at start: moves the Fence onto randomly picked spots. Seed from -LOSellSeed= with test hooks. */
	static void Shuffle(UWorld* World, int32 Count, int32 Seed);
};

/** The smuggler's van in the Outskirts: buys cargo cases (hot or not) from residents, people who own a plot here.
 *  Pays SmugglerRate of their value plus a bonus for each territory you or your clan hold; paid as a cash pile. */
UCLASS()
class LAST_OUT_API ALOSmugglerVan : public ALOInteractableActor
{
	GENERATED_BODY()

public:
	ALOSmugglerVan();
	virtual FText GetInteractPrompt(const ALOCharacter* User) const override;
	virtual bool CanInteract(const ALOCharacter* User, FText& OutReason) const override;
	virtual float GetInteractRange() const override { return 260.f; }
	virtual void OnInteractCompleted(ALOCharacter* User) override;

	static bool IsResident(const UWorld* World, const ALOPlayerState* PS);
	/** Sale bonus from territories held (0.1 each, up to 0.3). */
	static float Bonus(const UWorld* World, const ALOPlayerState* PS);
};
