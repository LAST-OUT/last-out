// LAST OUT - street shop counter: opens the store's own page (DT_Shops, Tools/lo_shops.py).
#pragma once

#include "CoreMinimal.h"
#include "World/LOWorldActors.h"
#include "LOShopCounter.generated.h"

/** Purchases one stock line has left before the counter restocks. */
USTRUCT()
struct FLOShopStockLeft
{
	GENERATED_BODY()

	UPROPERTY() FName ItemId;
	UPROPERTY() int32 Left = 0;
};

/** The counter in a storefront. Put one per store, with clear floor in front and no other station beside it. */
UCLASS()
class LAST_OUT_API ALOShopCounter : public ALOInteractableActor
{
	GENERATED_BODY()

public:
	ALOShopCounter();
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& Out) const override;
	virtual void BeginPlay() override;

	virtual FText GetInteractPrompt(const ALOCharacter* User) const override;
	virtual FText GetInteractTitle() const override;
	virtual bool CanInteract(const ALOCharacter* User, FText& OutReason) const override;
	virtual void OnInteractCompleted(ALOCharacter* User) override;

	/** Store id: GunStore, Clinic, Hardware, Pawn, Clothes, Food. */
	UPROPERTY(EditAnywhere, Replicated, BlueprintReadOnly, Category = "Last Out") FName ShopId = TEXT("Food");
	/** Purchases left per stock line (lines with no limit are not listed). */
	UPROPERTY(Replicated) TArray<FLOShopStockLeft> StockLeft;
	/** Seconds between restocks. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Last Out") float RestockSeconds = 900.f;

	/** Purchases left of a line: -1 = no limit. */
	int32 GetLeft(FName ItemId) const;
	/** Server: restocks when due, then takes one purchase of the line. False when sold out. */
	bool TakeOne(FName ItemId);
	/** The counter of a store the player stands at, if any. */
	static ALOShopCounter* FindNear(const UWorld* World, const FVector& Location, FName Shop = NAME_None, double Reach = 450.0);

private:
	void Restock();
	double NextRestock = 0.0;
};
