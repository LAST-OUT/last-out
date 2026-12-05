// LAST OUT - infrastructure in the Outskirts: depots that buff the houses around them. Dealt at random per world.
#pragma once

#include "CoreMinimal.h"
#include "World/LOWorldActors.h"
#include "LOInfra.generated.h"

UENUM(BlueprintType)
enum class ELOInfraKind : uint8
{
	None,
	/** Weapons and ammunition bought at a house nearby cost less. */
	Armoury,
	/** Other gear (armour, helmets, kit) bought at a house nearby costs less. */
	Quartermaster,
	/** Workshops nearby finish their jobs faster. */
	FieldLab
};

/**
 * Owner design (reference round 14): infrastructure "provides benefits to adjacent settlements", and where it stands
 * is not fixed: each world deals the kinds onto a few of the sites, so the best plots differ from server to server.
 * Pure rules here; the deal itself is seeded and unit tested.
 */
namespace LOInfra
{
	/** A plot post this close (2D) to a live site gets its buff. */
	constexpr float Radius = 2800.f;
	/** Armoury and Quartermaster: price rate at a house they cover. */
	constexpr float ShopRate = 0.85f;
	/** Field Lab: workshop jobs run this many times as fast. */
	constexpr float LabSpeed = 1.35f;
	/** The kinds dealt in every world, one site each. */
	constexpr int32 KindCount = 3;

	inline uint8 Bit(ELOInfraKind Kind) { return uint8(1u << uint8(Kind)); }
	inline bool Has(uint8 Mask, ELOInfraKind Kind) { return Kind != ELOInfraKind::None && (Mask & Bit(Kind)) != 0; }
	/** Weapons and their rounds count for the Armoury; everything else for the Quartermaster. */
	LAST_OUT_API bool IsArms(FName ItemId);
	/** Price rate for this item bought at a house with these buffs (1 = full price). */
	LAST_OUT_API float GearRate(uint8 Mask, FName ItemId);
	/** Kind per site (sites in SiteIndex order): KindCount of them get a kind, the rest None. */
	LAST_OUT_API TArray<ELOInfraKind> Deal(int32 NumSites, int32 Seed);
	LAST_OUT_API FText Name(ELOInfraKind Kind);
	LAST_OUT_API FText Describe(ELOInfraKind Kind);
	/** Buffs of the live sites within Radius of a spot. */
	LAST_OUT_API uint8 Near(const UWorld* World, const FVector& Location);
}

/** A depot site in the Outskirts. Placed by the map build; the server deals it a kind at start or removes it. */
UCLASS()
class LAST_OUT_API ALOInfraSite : public ALOInteractableActor
{
	GENERATED_BODY()

public:
	ALOInfraSite();
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& Out) const override;
	virtual FText GetInteractPrompt(const ALOCharacter* User) const override;
	virtual bool CanInteract(const ALOCharacter* User, FText& OutReason) const override;
	virtual float GetInteractRange() const override { return 320.f; }
	virtual void OnInteractCompleted(ALOCharacter* User) override;

	/** Order in the deal, set by the map build (1, 2, 3 ...). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Last Out") int32 SiteIndex = 0;
	UPROPERTY(ReplicatedUsing = OnRep_Kind, BlueprintReadOnly, Category = "Last Out") ELOInfraKind Kind = ELOInfraKind::None;

	/** Server, at start: deals the kinds onto the sites, removes the unused ones and gives every plot its buffs. */
	static void DealAll(UWorld* World, int32 Seed);

private:
	UFUNCTION() void OnRep_Kind();
};
