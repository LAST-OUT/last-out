// LAST OUT - the Outskirts: plots, shared storage, workshops, base raids and territory. Persistent per world.
#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "World/LOWorldActors.h"
#include "LOBase.generated.h"

class ALOPlayerController;
class ALOPlayerState;
struct FLOSocialData;

USTRUCT()
struct FLOJob
{
	GENERATED_BODY()

	UPROPERTY() FName RecipeId;
	UPROPERTY() FDateTime Done = FDateTime(0);
};

/** Everything saved about one plot. */
USTRUCT()
struct FLOPlotData
{
	GENERATED_BODY()

	UPROPERTY() FName PlotId;
	UPROPERTY() FString OwnerKey;
	/** Party and clan members of the owner may use it. */
	UPROPERTY() bool bShared = true;
	UPROPERTY() int32 DoorLevel = 1;
	UPROPERTY() int32 StorageLevel = 1;
	UPROPERTY() int32 WorkshopLevel = 0;
	UPROPERTY() int32 GarageLevel = 0;
	/** Counting machines on the laundering desk, 0 to 3. */
	UPROPERTY() int32 LaunderLevel = 0;
	/** Yard fence: 1 HESCO and sandbags (free, jumpable), 2 barbed wire (cuts whoever hops it), 3 concrete wall. Capped by the plot tier. */
	UPROPERTY() int32 FenceLevel = 1;
	/** Fuses fitted in the security box, as item ids. */
	UPROPERTY() TArray<FName> Fuses;
	/** Vehicle papers filed in the garage key box, as vehicle ids. Anyone who may use the plot can take these out. */
	UPROPERTY() TArray<FName> KeyBox;
	/** House Plan: crates slotted into the house (furniture, containers, racks), as item ids. */
	UPROPERTY() TArray<FName> Plan;
	UPROPERTY() int32 Spent = 0;
	UPROPERTY() TArray<FLOItemInstance> Storage;
	UPROPERTY() TArray<FLOJob> Jobs;
};

USTRUCT()
struct FLOTerritoryData
{
	GENERATED_BODY()

	UPROPERTY() FName Id;
	/** A clan when the taker has one, else a single player. */
	UPROPERTY() FGuid ClanId;
	UPROPERTY() FString OwnerKey;
	UPROPERTY() FString OwnerName;
	UPROPERTY() FDateTime LastCollect = FDateTime(0);
};

USTRUCT()
struct FLOWorldData
{
	GENERATED_BODY()

	UPROPERTY() TArray<FLOPlotData> Plots;
	UPROPERTY() TArray<FLOTerritoryData> Territories;
	/** Scrip owed to players who were away when their property was sold. */
	UPROPERTY() TMap<FString, int64> Payouts;
};

/** House Plan slot sections. */
enum class ELOPlanSlot : uint8
{
	Furniture,
	Container,
	Rack
};

/** A crate that can be slotted into a House Plan, and what it does there. */
struct FLOPlanCrate
{
	FName Id;
	ELOPlanSlot Slot = ELOPlanSlot::Container;
	/** Storage rows it adds. */
	int32 Rows = 0;
	/** Workshop jobs it lets run at once. */
	int32 Jobs = 0;
	/** Workshop speed it multiplies by (1 = none). */
	float Speed = 1.f;
	/** Only one of these per house. */
	bool bUnique = false;
};

/** House Plan rules, unit tested. Slots per tier: T1 1/2/1, T2 2/4/2, T3 3/6/3 (furniture, containers, racks). */
namespace LOPlan
{
	LAST_OUT_API int32 Slots(int32 Tier, ELOPlanSlot Slot);
	LAST_OUT_API const TArray<FLOPlanCrate>& Crates();
	LAST_OUT_API const FLOPlanCrate* Find(FName ItemId);
	LAST_OUT_API int32 Count(const TArray<FName>& Plan, ELOPlanSlot Slot);
	/** Why a crate may not be slotted, or empty if it may. */
	LAST_OUT_API FString CanFit(const TArray<FName>& Plan, FName ItemId, int32 Tier);
	LAST_OUT_API int32 ExtraRows(const TArray<FName>& Plan);
	LAST_OUT_API int32 ExtraJobs(const TArray<FName>& Plan);
	LAST_OUT_API float Speed(const TArray<FName>& Plan);
	LAST_OUT_API FText SlotName(ELOPlanSlot Slot);
	LAST_OUT_API FText Describe(FName ItemId);
}

/** Pure rules, unit tested. */
namespace LOBase
{
	LAST_OUT_API bool CanUse(const FLOPlotData& Plot, const FString& Key, const FLOSocialData& Social);
	/** Sell, transfer and demolish: the owner, or an admin of the owner's clan. */
	LAST_OUT_API bool CanManage(const FLOPlotData& Plot, const FString& Key, const FLOSocialData& Social);
	LAST_OUT_API FIntPoint StorageSize(int32 Level);
	/** The storage grid with the House Plan containers and racks added. */
	LAST_OUT_API FIntPoint StorageSize(const FLOPlotData& Plot);
	/** Workshop jobs that may run at once: 2 per level plus House Plan furniture. */
	LAST_OUT_API int32 JobSlots(const FLOPlotData& Plot);
	/** Why a crate may not come out of the plan now (the storage or the workshop would not hold what it has), or empty. */
	LAST_OUT_API FString CanPull(const FLOPlotData& Plot, int32 Slot);
	/** Moves finished jobs into storage. Jobs whose output does not fit wait. Returns true if anything changed. */
	LAST_OUT_API bool FinishJobs(FLOPlotData& Plot, const FDateTime& Now);
	/** Speed: extra rate from outside the plot (a Field Lab nearby), 1 = none. */
	LAST_OUT_API bool StartJob(FLOPlotData& Plot, FName RecipeId, const FDateTime& Now, FString& OutError, float Speed = 1.f);
	LAST_OUT_API int64 TerritoryIncome(const FLOTerritoryData& Data, int32 PerHour, const FDateTime& Now);
	/** A door's defence: its level (at least 1) plus the fuses in the security box. Breaching tools must add up to it. */
	inline int32 DoorDefence(int32 DoorLevel, int32 FuseDefence = 0) { return FMath::Max(1, DoorLevel) + FuseDefence; }
	/** The best yard fence a plot of this tier can have (its tier, 1 to 3). */
	inline int32 FenceMax(int32 Tier) { return FMath::Clamp(Tier, 1, 3); }
	/** Health a hop over barbed wire costs. */
	constexpr float WireDamage = 20.f;
	/** Fuse slots in the security box by plot tier: T1 2, T2 3, T3 4. */
	inline int32 FuseSlots(int32 Tier) { return FMath::Clamp(Tier + 1, 2, 4); }
	/** Defence the fitted fuses add. Only one red fuse counts. */
	LAST_OUT_API int32 FuseDefence(const TArray<FName>& Fuses);
	/** Why a fuse may not be fitted, or empty if it may. */
	LAST_OUT_API FString CanFitFuse(const TArray<FName>& Fuses, FName ItemId, int32 Tier);
	/** Papers items are "Papers" + vehicle id. */
	inline FName PapersFor(FName VehicleId) { return FName(*(FString(TEXT("Papers")) + VehicleId.ToString())); }
	inline FName VehicleForPapers(FName ItemId) { const FString S = ItemId.ToString(); return S.StartsWith(TEXT("Papers")) ? FName(*S.RightChop(6)) : NAME_None; }
	/** Key box hooks: two per garage level. */
	inline int32 KeySlots(int32 GarageLevel) { return FMath::Max(0, GarageLevel * 2); }
	/** Breaching points carried. */
	LAST_OUT_API int32 BreachingCarried(const FLOInventoryData& Inventory);
	/** Uses up tools, strongest first, until Defence is met. False (and nothing used) if they do not add up. */
	LAST_OUT_API bool UseBreaching(FLOInventoryData& Inventory, int32 Defence);
}

/**
 * TEST STORE: one JSON file per world name (-LOWorld=). Only the one Outskirts process of a world writes it.
 * Production replaces this with a database and one owner process per district.
 */
UCLASS()
class LAST_OUT_API ULOWorldSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	/** Read errors leave the world closed, so a broken file is never overwritten by an empty one. */
	bool Open(const FString& InWorldName);
	bool IsOpen() const { return bOpen; }
	const FLOWorldData& Get() const { return Data; }
	FLOPlotData* FindPlot(FName Id) { return Data.Plots.FindByPredicate([Id](const FLOPlotData& P) { return P.PlotId == Id; }); }
	FLOTerritoryData* FindTerritory(FName Id) { return Data.Territories.FindByPredicate([Id](const FLOTerritoryData& T) { return T.Id == Id; }); }
	/** Mutates a copy; it replaces the live world only if Mutate returns true and the save works. */
	bool Change(TFunctionRef<bool(FLOWorldData&)> Mutate, FString& OutError);

private:
	FString GetPath() const;
	FString WorldName;
	FLOWorldData Data;
	bool bOpen = false;
	/** Revision at the State service (-LOState=). */
	int64 RemoteRev = 0;
};

UENUM()
enum class ELOPlotAction : uint8
{
	Buy,
	Upgrade,
	ToggleShared,
	Sell,
	Transfer,
	Store,
	Take,
	Craft,
	TakeVehicle,
	FitFuse,
	PullFuse,
	KeyIn,
	KeyOut,
	Retrieve,
	FitCrate,
	PullCrate
};

UENUM(BlueprintType)
enum class ELOStationKind : uint8
{
	Storage,
	Workshop,
	Garage,
	Door,
	/** Laundering desk: in every built house. */
	Desk,
	/** Wardrobe: change hair and clothes. In every built house. */
	Wardrobe,
	/** Operation Board: lifetime feats and their rewards. In every built house. */
	Board,
	/** House Plan: a framed blueprint where crates are slotted. In every built house. */
	Plan
};

/** Plot post. Shows who owns the plot, and opens its page. Local -X is the middle of the plot. */
UCLASS()
class LAST_OUT_API ALOPlot : public ALOInteractableActor
{
	GENERATED_BODY()

public:
	ALOPlot();
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& Out) const override;
	virtual void BeginPlay() override;
	virtual FText GetInteractPrompt(const ALOCharacter* User) const override;
	virtual bool CanInteract(const ALOCharacter* User, FText& OutReason) const override;
	virtual void OnInteractCompleted(ALOCharacter* User) override;

	UPROPERTY(EditAnywhere, Replicated, BlueprintReadOnly, Category = "Last Out") FName PlotId;
	UPROPERTY(EditAnywhere, Replicated, BlueprintReadOnly, Category = "Last Out") int32 Tier = 1;

	UPROPERTY(ReplicatedUsing = OnRep_Plot, BlueprintReadOnly, Category = "Last Out") FString OwnerName;
	UPROPERTY(ReplicatedUsing = OnRep_Plot, BlueprintReadOnly, Category = "Last Out") int32 DoorLevel = 0;
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Last Out") int32 StorageLevel = 0;
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Last Out") int32 WorkshopLevel = 0;
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Last Out") int32 GarageLevel = 0;
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Last Out") int32 LaunderLevel = 0;
	UPROPERTY(ReplicatedUsing = OnRep_Plot, BlueprintReadOnly, Category = "Last Out") int32 FenceLevel = 0;
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Last Out") bool bShared = true;
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Last Out") TArray<FName> Fuses;
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Last Out") TArray<FName> KeyBox;
	UPROPERTY(ReplicatedUsing = OnRep_Plot, BlueprintReadOnly, Category = "Last Out") TArray<FName> Plan;
	/** Where a House Plan piece stands, relative to the plot (same space as the stations). */
	static FTransform PlanSpot(ELOPlanSlot Slot, int32 Index);
	/** Infrastructure buffs this plot gets from depots nearby (LOInfra bits). Set by the server at start. */
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Last Out") uint8 InfraMask = 0;
	int32 GetDefence() const { return LOBase::DoorDefence(DoorLevel, LOBase::FuseDefence(Fuses)); }
	/** Server world time until which raiders can get at the storage. */
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Last Out") double BreachedUntil = 0.0;

	int32 GetPrice() const;
	int32 GetUpgradePrice(FName What) const;
	bool IsBreached() const;

	/** Server: copies saved data into replicated state. */
	void Sync();
	/** Server: how much of the storage a breach may still take. */
	int32 StealsLeft = 0;

	/** Picture runs only: shows the house built, with a door and a garage, without any saved owner. */
	void ShowBuiltForPreview();

private:
	UFUNCTION() void OnRep_Plot();
	/** The building. Hidden until the plot is owned. */
	UPROPERTY(VisibleAnywhere, Category = "Last Out") TObjectPtr<USceneComponent> Building;
	/** A lamp under the roof beam. */
	UPROPERTY(VisibleAnywhere, Category = "Last Out") TObjectPtr<class UPointLightComponent> RoomLight;
	/** House Plan furniture in the room (clients only), rebuilt when the plan changes. */
	UPROPERTY(Transient) TArray<TObjectPtr<UStaticMeshComponent>> PlanProps;
	TArray<FName> ShownPlan;
	void RefreshPlanProps();
	/** The yard fence: collision runs, a wire zone over barbed wire, and the look. Built on the server too (it blocks). */
	UPROPERTY(Transient) TArray<TObjectPtr<UPrimitiveComponent>> FenceParts;
	int32 ShownFence = -1;
	void RefreshFence();
	UFUNCTION() void OnWire(UPrimitiveComponent* Zone, AActor* Other, UPrimitiveComponent* OtherComp, int32 BodyIndex, bool bFromSweep, const FHitResult& Sweep);
	TMap<TWeakObjectPtr<AActor>, double> LastCut;

};

/** A working part of a base. Spawned by its plot on the server. */
UCLASS()
class LAST_OUT_API ALOPlotStation : public ALOInteractableActor
{
	GENERATED_BODY()

public:
	ALOPlotStation();
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& Out) const override;
	virtual FText GetInteractPrompt(const ALOCharacter* User) const override;
	virtual bool CanInteract(const ALOCharacter* User, FText& OutReason) const override;
	virtual float GetInteractSecondsFor(const ALOCharacter* User) const override;
	virtual void OnInteractStarted(ALOCharacter* User) override;
	virtual void OnInteractCancelled(ALOCharacter* User) override;
	virtual void OnInteractCompleted(ALOCharacter* User) override;

	UPROPERTY(ReplicatedUsing = OnRep_Station, BlueprintReadOnly, Category = "Last Out") ELOStationKind Kind = ELOStationKind::Storage;
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Last Out") TObjectPtr<ALOPlot> Plot;
	UPROPERTY(ReplicatedUsing = OnRep_Station, BlueprintReadOnly, Category = "Last Out") bool bOpen = false;

	void Setup(ALOPlot* InPlot, ELOStationKind InKind);
	void SetOpen(bool bNewOpen);

private:
	UFUNCTION() void OnRep_Station();
	bool IsBreaching(const ALOCharacter* User) const;
	FTimerHandle CloseTimer;
	/** Doors only: the security fuse box on the wall beside the door. Art only, no collision. */
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Panel;
};

/** Hold it with your clan. Pays scrip over time to whoever holds it. */
UCLASS()
class LAST_OUT_API ALOTerritory : public ALOInteractableActor
{
	GENERATED_BODY()

public:
	ALOTerritory();
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& Out) const override;
	virtual void BeginPlay() override;
	virtual FText GetInteractPrompt(const ALOCharacter* User) const override;
	virtual bool CanInteract(const ALOCharacter* User, FText& OutReason) const override;
	virtual float GetInteractSecondsFor(const ALOCharacter* User) const override;
	virtual float GetInteractRange() const override { return 320.f; }
	virtual void OnInteractStarted(ALOCharacter* User) override;
	virtual void OnInteractCompleted(ALOCharacter* User) override;

	UPROPERTY(EditAnywhere, Replicated, BlueprintReadOnly, Category = "Last Out") FName TerritoryId;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Last Out") FText DisplayName;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Last Out") int32 IncomePerHour = 120;
	UPROPERTY(ReplicatedUsing = OnRep_Holder, BlueprintReadOnly, Category = "Last Out") FString OwnerName;
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Last Out") FGuid ClanId;

	bool IsHeldBy(const ALOPlayerState* PS) const;
	void Sync();

private:
	UFUNCTION() void OnRep_Holder();
};

/** A sash window in a house side wall. Shut, the glass stops people and bullets; anyone who may use the house can
 *  slide it up to shoot out at raiders, and down again. Spawned by its plot (two per built house); state is shared. */
UCLASS()
class LAST_OUT_API ALOHouseWindow : public ALOInteractableActor
{
	GENERATED_BODY()

public:
	ALOHouseWindow();
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& Out) const override;
	virtual FText GetInteractPrompt(const ALOCharacter* User) const override;
	virtual bool CanInteract(const ALOCharacter* User, FText& OutReason) const override;
	virtual float GetInteractSeconds() const override { return 0.6f; }
	virtual void OnInteractCompleted(ALOCharacter* User) override;

	/** Server: puts it in the side wall of the plot's house (Side -1 left, 1 right). */
	void Setup(ALOPlot* InPlot, int32 InSide);

	UPROPERTY(ReplicatedUsing = OnRep_Open, BlueprintReadOnly, Category = "Last Out") TObjectPtr<ALOPlot> Plot;
	UPROPERTY(ReplicatedUsing = OnRep_Open, BlueprintReadOnly, Category = "Last Out") int32 Side = 0;
	UPROPERTY(ReplicatedUsing = OnRep_Open, BlueprintReadOnly, Category = "Last Out") bool bOpen = false;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Last Out") TObjectPtr<UStaticMeshComponent> Glass;
	/** T2 and T3 houses: blinds behind the glass, worked by a cord beside the frame. Down, nobody outside can see
	 *  in; they stop no bullets. */
	UPROPERTY(ReplicatedUsing = OnRep_Open, BlueprintReadOnly, Category = "Last Out") bool bBlinds = false;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Last Out") TObjectPtr<UStaticMeshComponent> BlindSlats;
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Last Out") TObjectPtr<class ALOWindowCord> Cord;

	/** Where the window sits in plot space (ground level), for the house walls and the window. */
	static FVector LocalSpot(int32 InSide) { return FVector(-600.f, InSide * 490.f, 170.f); }
	/** Houses of this tier and up have blinds. */
	static constexpr int32 BlindsTier = 2;

	/** The window and its cord: worked from inside, by anyone who may use the house. */
	bool CanWork(const ALOCharacter* User, FText& OutReason) const;
	virtual void Destroyed() override;

	/** Moves the sash, the blinds and the collision to match bOpen and bBlinds (also used by the preview house). */
	UFUNCTION() void OnRep_Open();
};

/** The blind cord beside a T2/T3 house window: pulls the blinds down or up. Spawned by its window. */
UCLASS()
class LAST_OUT_API ALOWindowCord : public ALOInteractableActor
{
	GENERATED_BODY()

public:
	ALOWindowCord();
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& Out) const override;
	virtual FText GetInteractPrompt(const ALOCharacter* User) const override;
	virtual bool CanInteract(const ALOCharacter* User, FText& OutReason) const override;
	virtual float GetInteractSeconds() const override { return 0.4f; }
	virtual float GetInteractRange() const override { return 200.f; }
	virtual void OnInteractCompleted(ALOCharacter* User) override;

	/** Server: hangs it beside the window frame, on the room side. */
	void Setup(ALOHouseWindow* InWindow);

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Last Out") TObjectPtr<ALOHouseWindow> Window;
};

/** Secures contested loot without leaving. Only in the Outskirts, where there is no fresh instance to return to. */
UCLASS()
class LAST_OUT_API ALOStash : public ALOInteractableActor
{
	GENERATED_BODY()

public:
	ALOStash();
	virtual FText GetInteractPrompt(const ALOCharacter* User) const override;
	virtual bool CanInteract(const ALOCharacter* User, FText& OutReason) const override;
	virtual float GetInteractSeconds() const override { return 8.f; }
	virtual void OnInteractCompleted(ALOCharacter* User) override;
};
