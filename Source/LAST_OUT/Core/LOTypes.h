// LAST OUT - shared types, data table rows and project settings.
#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "Engine/DeveloperSettings.h"
#include "Engine/StaticMesh.h"
#include "LOTypes.generated.h"

class UStaticMesh;
class UTexture2D;

DECLARE_LOG_CATEGORY_EXTERN(LogLastOut, Log, All);

UENUM(BlueprintType)
enum class ELOPlayerRole : uint8
{
	Settler,
	Raider,
	Bluefor
};

/** Where the money page was opened: what it may do there. */
UENUM(BlueprintType)
enum class ELOMoneyPlace : uint8
{
	/** Laundering desk in a house. */
	Desk,
	/** Bank counter: open an account, withdraw. */
	Bank,
	/** Cash machine: withdraw only. */
	Atm,
	/** Roulette table in Black Perch: chips and spins. */
	Casino
};

UENUM(BlueprintType)
enum class ELOInteractMode : uint8
{
	Press,
	Hold
};

UENUM(BlueprintType)
enum class ELORaidAlertType : uint8
{
	Started,
	LootTaken,
	Resolved,
	/** A very hot Raider's position, refreshed every few seconds. */
	Tracked,
	/** A camera saw a mask. Not tied to a raid. */
	Sighting
};

UENUM(BlueprintType)
enum class ELOGearSlot : uint8
{
	None,
	Primary,
	Sidearm,
	Armor,
	Helmet
};

/** One item (or stack). InstanceId is the identity used by every ledger: it must exist in exactly one place. */
USTRUCT(BlueprintType)
struct FLOItemInstance
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly) FGuid InstanceId;
	UPROPERTY(BlueprintReadOnly) FName ItemId;
	UPROPERTY(BlueprintReadOnly) int32 Quantity = 1;
	UPROPERTY(BlueprintReadOnly) FIntPoint Pos = FIntPoint::ZeroValue;
	UPROPERTY(BlueprintReadOnly) bool bRotated = false;

	/** Unsecured raid loot. Never written to a profile. */
	UPROPERTY(BlueprintReadOnly) bool bContested = false;

	/** Role-issued equipment. Never saved, sold or dropped. */
	UPROPERTY(BlueprintReadOnly) bool bFactionIssue = false;

	/** Free starter gear. Drops and counts as evidence like anything else (owner decision). Spare accounts could farm this until real identity exists. */
	UPROPERTY(BlueprintReadOnly) bool bStarter = false;

	/** In its gear slot: takes no grid space. Stays in Items, so every drop, arrest, save and extraction rule covers it. */
	UPROPERTY(BlueprintReadOnly) bool bEquipped = false;
	/** Rounds in the magazine, or protection left in armor. */
	UPROPERTY(BlueprintReadOnly) int32 Charge = 0;

	/** The extraction that secured this item. Required for protected selling. */
	UPROPERTY(BlueprintReadOnly) FGuid ExtractionId;

	bool IsValid() const { return InstanceId.IsValid() && !ItemId.IsNone() && Quantity > 0; }
	static FLOItemInstance Make(FName InItemId, int32 InQuantity, bool bInContested);
};

USTRUCT(BlueprintType)
struct FLOInventoryData
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly) TArray<FLOItemInstance> Items;
	UPROPERTY(BlueprintReadOnly) FLOItemInstance Backpack;
	UPROPERTY(BlueprintReadOnly) FIntPoint Size = FIntPoint(8, 5);

	const FLOItemInstance* Find(const FGuid& Id) const;
	int32 CountContested() const;

	/** Grid rules. All item placement goes through these. */
	static FIntPoint GetFootprint(const FLOItemInstance& Item);
	bool CanPlace(const FLOItemInstance& Item, FIntPoint Pos, bool bRotated) const;
	bool TryAdd(FLOItemInstance Item);
	bool TryMove(const FGuid& Id, FIntPoint Pos, bool bRotated);
	bool TryEquipBackpack(const FGuid& Id, FIntPoint BaseSize);
	bool TryUnequipBackpack(FIntPoint BaseSize);
	void RefreshSize(FIntPoint BaseSize);
	int32 Count(FName ItemId) const;
	/** Removes exactly this many, or nothing. */
	bool Consume(FName ItemId, int32 Quantity);

	const FLOItemInstance* Worn(ELOGearSlot Slot) const;
	FLOItemInstance* Worn(ELOGearSlot Slot);
	/** Swaps with whatever is in the slot. Changes nothing when the old piece does not fit in the grid. */
	bool TryEquipGear(const FGuid& Id);
	bool TryUnequipGear(const FGuid& Id);
};

USTRUCT(BlueprintType)
struct FLOItemRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly) FText DisplayName;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) FIntPoint GridSize = FIntPoint(1, 1);
	UPROPERTY(EditAnywhere, BlueprintReadOnly) int32 BaseValue = 10;
	/** Extra grid rows granted while equipped as a backpack. 0 = not a backpack. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly) int32 BackpackRows = 0;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) bool bSellable = true;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) FLinearColor Color = FLinearColor(0.3f, 0.35f, 0.4f);
	UPROPERTY(EditAnywhere, BlueprintReadOnly) TSoftObjectPtr<UTexture2D> Icon;
	/** UI icon name (an icon Tools/MakeUiArt.ps1 draws, e.g. "Gem"). None = picked from the item id and slot. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly) FName IconName;

	/** 0 plain, 1 to 4 gear tiers. Sets the colour in every menu. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Gear") int32 Tier = 0;
	/** Version of a weapon: 1 to 3. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Gear") int32 Mark = 0;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Gear") ELOGearSlot Slot = ELOGearSlot::None;
	/** Mesh in /Game/LastOut/Meshes, or a full path. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Gear") FName WornMesh;
	/** Eye point down the sights, in the worn gun mesh's space (0, along the barrel, up), for a mesh without a "Sight"
	 *  socket (the weapon-pack guns in Tools/lo_arms.py). Zero: unset, the eye sits just over the gun. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon") FVector SightOffset = FVector::ZeroVector;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon") FName AmmoId;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon") float Damage = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon") float Interval = 0.25f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon") int32 Pellets = 1;
	/** Half angle in degrees. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon") float Spread = 0.5f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon") float Range = 8000.f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon") int32 Magazine = 0;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon") float ReloadSeconds = 2.f;
	/** Damage it soaks before it is worn out. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Armor") int32 Protection = 0;
	/** Breaching tool: points it takes off a door's defence when used up. 0 = not a breaching tool. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Breaching") int32 Breaching = 0;
	/** Security fuse: defence it adds to a house door while fitted in the fuse box. 0 = not a fuse. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Breaching") int32 Defence = 0;
	/** Cargo case: carried in a cargo grid, sold sealed at the smuggler's van or cracked on the plot workshop. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cargo") bool bCargo = false;

	bool IsWeapon() const { return Slot == ELOGearSlot::Primary || Slot == ELOGearSlot::Sidearm; }
};

/** What a player shoots with right now: a rank weapon, worn gear or the street pistol everyone has. */
struct FLOWeaponStats
{
	float Damage = 25.f;
	float Interval = 0.25f;
	int32 Pellets = 1;
	float Spread = 0.4f;
	float Range = 8000.f;
	int32 Magazine = 12;
	float ReloadSeconds = 1.6f;
	/** None: never runs out. */
	FName AmmoId;
	FName Mesh;
	bool bLong = false;
};

/** One node of the unlock tree. Researched once with scrip; every copy has its own price. */
USTRUCT(BlueprintType)
struct FLOUnlockRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly) FText DisplayName;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) FName Branch;
	/** All of these first. They may sit in other branches. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly) TArray<FName> Requires;
	/** Needs a home in a district of at least this tier. 0 = anyone. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly) int32 District = 0;
	/** Needs this many completed extractions. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly) int32 Extractions = 0;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) int32 Cost = 100;
	/** What the node opens: an item to buy, a vehicle to buy or a recipe to make. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly) FName ItemId;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) int32 Quantity = 1;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) int32 Price = 0;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) FName VehicleId;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) FName RecipeId;
	/** Place in the drawn tree. Column counts inside the branch, row goes down. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly) FIntPoint Cell = FIntPoint::ZeroValue;
};

/** DT_Shops (Tools/lo_shops.py): a street store's header row (ItemId None) or one line of its stock. */
USTRUCT(BlueprintType)
struct FLOShopRow : public FTableRowBase
{
	GENERATED_BODY()

	/** Store id: GunStore, Clinic, Hardware, Pawn, Clothes, Food. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly) FName Shop;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) FName ItemId;
	/** Header row: the store's name, kicker line and icon. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly) FText DisplayName;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) FText Kicker;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) FName IconName;
	/** Stock row: price of one purchase, items per purchase, purchases per restock (0 = never runs out). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly) int32 Price = 0;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) int32 Quantity = 1;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) int32 Stock = 0;
	/** Unlock node the buyer needs first (weapons). None = anyone. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly) FName Unlock;
	/** Header row: share of an item's value the store pays when it buys (0 = does not buy). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly) float BuyRate = 0.f;
};

USTRUCT(BlueprintType)
struct FLOLootEntry
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly) FName ItemId;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) int32 MinQuantity = 1;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) int32 MaxQuantity = 1;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) float Chance = 1.f;
};

USTRUCT(BlueprintType)
struct FLOObjectiveRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly) FText DisplayName;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) float RaidSeconds = 6.f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) float RestockSeconds = 180.f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) TArray<FLOLootEntry> Loot;
	/** Pool mode when MaxPicks > 0: entries with Chance >= 1 always drop, then MinPicks..MaxPicks weighted picks
	 *  (Chance is the weight) without repeats from the rest. 0 keeps the old roll of every entry on its own. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly) int32 MinPicks = 0;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) int32 MaxPicks = 0;
	/** Restock time is RestockSeconds times a random 0.75..1.5, so nobody can time a spot. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly) bool bRandomRestock = false;
	/** Chance that a restock leaves the spot picked clean until the next one. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly) float PickedOverChance = 0.f;
	/** Pool mode: the same player raiding the same spot again within this many seconds gets half the picks. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly) float RepeatSeconds = 0.f;
};

USTRUCT(BlueprintType)
struct FLOZoneRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly) FText DisplayName;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) bool bAllowPvP = true;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) bool bAllowMaskUp = true;
	/** Protected Settlers can be hurt here. They still keep secured goods. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly) bool bDamageProtectedSettlers = false;
	/** A Raider killed here drops everything carried. If false, only contested loot drops. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly) bool bRaiderDropsSecured = true;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) bool bBlueforDropsSecured = false;
	/** Disconnecting as a Raider here also drops secured goods. Contested loot always drops. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly) bool bDisconnectDropsSecured = false;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) float ContainerLifetime = 600.f;
};

USTRUCT(BlueprintType)
struct FLORaidAlert
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly) FGuid IncidentId;
	UPROPERTY(BlueprintReadOnly) ELORaidAlertType Type = ELORaidAlertType::Started;
	UPROPERTY(BlueprintReadOnly) FText ObjectiveName;
	UPROPERTY(BlueprintReadOnly) FVector_NetQuantize Location;
};

/** An alarm going off: a robbed building's bell nearby, or a major target heard by the whole server. */
USTRUCT(BlueprintType)
struct FLOAlarm
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly) FGuid Id;
	/** What is ringing, e.g. "Bank vault". */
	UPROPERTY(BlueprintReadOnly) FText Title;
	/** Where, e.g. the district name. */
	UPROPERTY(BlueprintReadOnly) FText Place;
	UPROPERTY(BlueprintReadOnly) FVector_NetQuantize Location;
	/** Heard by every player on the server, with a map pin. Otherwise only those nearby. */
	UPROPERTY(BlueprintReadOnly) bool bServerWide = false;
	/** How long it shows. 0 = until a clear arrives. */
	UPROPERTY(BlueprintReadOnly) float Seconds = 0.f;
	/** Stops the alarm with this Id. */
	UPROPERTY(BlueprintReadOnly) bool bClear = false;
};

/** A place offered by travel terminals. */
USTRUCT(BlueprintType)
struct FLOTravelDestination
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Travel") FName Id;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Travel") FText DisplayName;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Travel") FText Description;
	/** Used to hide the place the player is already in. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Travel") FString MapName;
	/** TEST ONLY: comma separated ip:port list. -LOTravel<Id>=ip:port,ip:port overrides it. Empty = not open. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Travel") FString Addresses;
};

/** A BLUEFOR loadout. Index 0 is free; the others use up one ticket each time the officer deploys. */
USTRUCT(BlueprintType)
struct FLOBlueforRank
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rank") FText DisplayName;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rank") float MaxHealth = 100.f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rank") float WeaponDamage = 25.f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rank") float WeaponInterval = 0.25f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rank") int32 TicketPrice = 0;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rank") FLinearColor Trim = FLinearColor(0.05f, 0.25f, 0.9f);
};

USTRUCT(BlueprintType)
struct FLORecipe
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Recipe") FName Id;
	/** MinQuantity is used. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Recipe") TArray<FLOLootEntry> Inputs;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Recipe") FName OutputId;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Recipe") int32 OutputQuantity = 1;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Recipe") float Seconds = 60.f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Recipe") int32 WorkshopLevel = 1;
	/** Rolled when the job finishes, on top of the output (cargo cracking). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Recipe") TArray<FLOLootEntry> Extras;
	/** Node of the unlock tree this needs. None = open to everyone. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Recipe") FName Unlock;
};

USTRUCT(BlueprintType)
struct FLOVehicleRow
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Vehicle") FName Id;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Vehicle") FText DisplayName;
	/** 0 = free to borrow. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Vehicle") int32 Price = 0;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Vehicle") float MaxSpeed = 1500.f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Vehicle") float Acceleration = 700.f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Vehicle") float Health = 400.f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Vehicle") int32 Seats = 2;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Vehicle") FIntPoint TrunkSize = FIntPoint(4, 3);
	/** Cargo cases the trunk takes, whatever room is left (owner: buggy 1, van about 4, truck about 10). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Vehicle") int32 CargoCases = 2;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Vehicle") FName Unlock;
	/** Never offered in a menu. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Vehicle") bool bSpecial = false;
	/** Riders cannot be seen inside. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Vehicle") bool bClosed = false;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Vehicle") TSoftObjectPtr<UStaticMesh> Mesh;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Vehicle") TSoftObjectPtr<UStaticMesh> WheelMesh;
	/** Wheel centres: X along, Y out to either side, Z up, from the origin. Zero = placed from the size of the body. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Vehicle") FVector WheelFront = FVector::ZeroVector;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Vehicle") FVector WheelRear = FVector::ZeroVector;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Vehicle") float WheelRadius = 38.f;
	/** Moves every seat: X along, Y away from the middle, Z up. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Vehicle") FVector SeatShift = FVector::ZeroVector;
};

/** A named server: its own Black Perch and Outskirts. Crime instances are shared by the region. */
USTRUCT(BlueprintType)
struct FLOServerEntry
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Server") FName Id;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Server") FText DisplayName;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Server") FString Region;
	/** Where its Black Perch runs. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Server") FString Address;
	/** host:port of this server's State service. When set, joining asks the State for a Black Perch copy instead of using Address. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Server") FString State;
};

/** Project Settings > Game > Last Out. Data lives in tables so it can be edited without code. */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Last Out"))
class LAST_OUT_API ULOGameSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	virtual FName GetCategoryName() const override { return TEXT("Game"); }

	UPROPERTY(Config, EditAnywhere, Category = "Data") TSoftObjectPtr<UDataTable> ItemTable;
	UPROPERTY(Config, EditAnywhere, Category = "Data") TSoftObjectPtr<UDataTable> ObjectiveTable;
	UPROPERTY(Config, EditAnywhere, Category = "Data") TSoftObjectPtr<UDataTable> ZoneTable;
	UPROPERTY(Config, EditAnywhere, Category = "Data") TSoftObjectPtr<UDataTable> UnlockTable;

	/** Shops in Raven's Gate sell gear without the unlock, for this many times the price. */
	UPROPERTY(Config, EditAnywhere, Category = "Economy") float CityShopRate = 3.f;
	/** Highest gear tier a city shop has. */
	UPROPERTY(Config, EditAnywhere, Category = "Economy") int32 CityShopTier = 3;
	UPROPERTY(Config, EditAnywhere, Category = "Roles") float HeadshotScale = 1.5f;

	/** Slower than this, a vehicle only pushes. */
	UPROPERTY(Config, EditAnywhere, Category = "Road") float RunOverSpeed = 450.f;
	/** Damage at 1500 cm/s from a Raider or an officer who may hurt the victim. Settlers never do damage. */
	UPROPERTY(Config, EditAnywhere, Category = "Road") float RunOverDamage = 85.f;
	UPROPERTY(Config, EditAnywhere, Category = "Road") float KnockSeconds = 3.f;
	/** Hits before a Settler or officer is sent to the holding cell. One is forgiven every OffenceDecaySeconds. */
	UPROPERTY(Config, EditAnywhere, Category = "Road") int32 OffenceLimit = 2;
	UPROPERTY(Config, EditAnywhere, Category = "Road") float OffenceDecaySeconds = 180.f;
	/** -LOCellSeconds= overrides it on a server. */
	UPROPERTY(Config, EditAnywhere, Category = "Road") float CellSeconds = 60.f;

	UPROPERTY(Config, EditAnywhere, Category = "Inventory") FIntPoint BaseGridSize = FIntPoint(8, 5);

	UPROPERTY(Config, EditAnywhere, Category = "Roles") TArray<FName> BlueforIssue;
	UPROPERTY(Config, EditAnywhere, Category = "Roles") float WeaponDamage = 25.f;
	UPROPERTY(Config, EditAnywhere, Category = "Roles") float WeaponInterval = 0.25f;
	UPROPERTY(Config, EditAnywhere, Category = "Roles") float WeaponRange = 8000.f;
	UPROPERTY(Config, EditAnywhere, Category = "Roles") float RespawnSeconds = 5.f;

	/** How long an incident stays active after a cancelled raid that yielded no loot. */
	UPROPERTY(Config, EditAnywhere, Category = "Raids") float IncidentLingerSeconds = 45.f;
	/** Heat is 0 to MaxHeat. It raises fence prices and, from TrackHeat up, gives BLUEFOR the Raider's position. */
	UPROPERTY(Config, EditAnywhere, Category = "Raids") float MaxHeat = 5.f;
	UPROPERTY(Config, EditAnywhere, Category = "Raids") float TrackHeat = 3.f;
	UPROPERTY(Config, EditAnywhere, Category = "Raids") float HeatHoldSeconds = 30.f;
	UPROPERTY(Config, EditAnywhere, Category = "Raids") float HeatLossPerSecond = 0.05f;
	UPROPERTY(Config, EditAnywhere, Category = "Raids") float AlarmCutSeconds = 120.f;
	UPROPERTY(Config, EditAnywhere, Category = "Raids") float CameraRepairSeconds = 120.f;
	UPROPERTY(Config, EditAnywhere, Category = "Roles") float MaskSeconds = 2.5f;
	/** The fence buys unsecured goods on the spot for this share of their value, plus a bonus per heat level. */
	UPROPERTY(Config, EditAnywhere, Category = "Economy") float FenceRate = 0.5f;
	UPROPERTY(Config, EditAnywhere, Category = "Economy") float FenceHeatBonus = 0.06f;
	/** The smuggler's van pays this share of a cargo case's value, plus 10% per territory held (up to 30%). */
	UPROPERTY(Config, EditAnywhere, Category = "Economy") float SmugglerRate = 0.9f;
	/** How many of the map's sell spots get a Fence when a server starts. */
	UPROPERTY(Config, EditAnywhere, Category = "Economy") int32 FenceSpots = 2;
	UPROPERTY(Config, EditAnywhere, Category = "Roles") float MedKitHeal = 50.f;
	UPROPERTY(Config, EditAnywhere, Category = "Roles") float PlateArmor = 50.f;

	UPROPERTY(Config, EditAnywhere, Category = "Roles") TArray<FLOBlueforRank> BlueforRanks;
	/** A Raider at or below this share of full health can be arrested without surrendering. */
	UPROPERTY(Config, EditAnywhere, Category = "Roles") float ArrestHealthShare = 0.35f;
	UPROPERTY(Config, EditAnywhere, Category = "Roles") float ArrestSeconds = 3.f;

	/** Length of a BLUEFOR shift. -LOShiftSeconds= overrides it on a server. */
	UPROPERTY(Config, EditAnywhere, Category = "Roles") float ShiftSeconds = 3600.f;
	/** Last part of a shift, when the player is told to wrap up. Never more than half the shift. */
	UPROPERTY(Config, EditAnywhere, Category = "Roles") float ShiftWarningSeconds = 300.f;

	/** Share of base value that evidence adds to the shift pay, split between everyone on duty. */
	UPROPERTY(Config, EditAnywhere, Category = "Economy") float RecoveryBountyRate = 0.25f;
	/** Chance for each piece of evidence to be kept as part of the salary instead of being paid out as money. */
	UPROPERTY(Config, EditAnywhere, Category = "Economy") float SalaryLootChance = 0.15f;
	UPROPERTY(Config, EditAnywhere, Category = "Economy") float MarketRate = 1.f;
	UPROPERTY(Config, EditAnywhere, Category = "Economy") int32 ClanPrice = 500;

	/** Selling needs a mask on. If false, only protected Settlers can sell (the original design). */
	UPROPERTY(Config, EditAnywhere, Category = "Economy") bool bMarketRequiresMask = true;

	/** Given once per profile by Rook. MinQuantity is used. Kit items were never extracted, so they cannot be sold. */
	UPROPERTY(Config, EditAnywhere, Category = "Black Perch") TArray<FLOLootEntry> StarterKit;
	UPROPERTY(Config, EditAnywhere, Category = "Black Perch") FIntPoint LockerGridSize = FIntPoint(6, 4);

	UPROPERTY(Config, EditAnywhere, Category = "Servers") TArray<FLOServerEntry> Servers;
	static constexpr int32 SkinCount = 6;
	static FLinearColor GetSkinColor(int32 Index)
	{
		static const FLinearColor Tones[SkinCount] = { FLinearColor(0.72f, 0.46f, 0.34f), FLinearColor(0.58f, 0.34f, 0.22f), FLinearColor(0.42f, 0.23f, 0.13f), FLinearColor(0.28f, 0.14f, 0.07f), FLinearColor(0.15f, 0.07f, 0.035f), FLinearColor(0.07f, 0.03f, 0.016f) };
		return Tones[FMath::Clamp(Index, 0, SkinCount - 1)];
	}

	/** Price per tier. */
	UPROPERTY(Config, EditAnywhere, Category = "Outskirts") TArray<int32> PlotPrices;
	UPROPERTY(Config, EditAnywhere, Category = "Outskirts") TArray<FLORecipe> Recipes;
	UPROPERTY(Config, EditAnywhere, Category = "Outskirts") TArray<FLOVehicleRow> Vehicles;
	/** Most items one breach can take, with and without someone from the base online. */
	UPROPERTY(Config, EditAnywhere, Category = "Outskirts") int32 RaidItemsDefended = 6;
	UPROPERTY(Config, EditAnywhere, Category = "Outskirts") int32 RaidItemsOffline = 2;
	static const FLORecipe* FindRecipe(FName Id) { return Get().Recipes.FindByPredicate([Id](const FLORecipe& R) { return R.Id == Id; }); }
	static const FLOVehicleRow* FindVehicle(FName Id) { return Get().Vehicles.FindByPredicate([Id](const FLOVehicleRow& V) { return V.Id == Id; }); }

	UPROPERTY(Config, EditAnywhere, Category = "Travel") TArray<FLOTravelDestination> Destinations;

	/** TEST ONLY: address of the fresh instance used by Return as Settler. -LOFreshInstance=ip:port overrides it. */
	UPROPERTY(Config, EditAnywhere, Category = "Travel") FString FreshInstanceAddress;

	/** Wipe schedule and scope are undecided. Nothing reads these to delete data yet. */
	UPROPERTY(Config, EditAnywhere, Category = "Wipe") bool bAutomaticWipesEnabled = false;
	UPROPERTY(Config, EditAnywhere, Category = "Wipe") int32 WipeCycleDays = 0;

	static const ULOGameSettings& Get() { return *GetDefault<ULOGameSettings>(); }
	/** Never null: out of range gives the first rank, or the defaults. */
	static const FLOBlueforRank& GetRank(int32 Index);
	static const FLOItemRow* FindItem(FName Id);
	static const FLOObjectiveRow* FindObjective(FName Id);
	static const FLOUnlockRow* FindUnlock(FName Id);
	static TArray<FName> GetUnlockIds();
	/** Colour of a gear tier, for cards and frames. */
	static FLinearColor GetTierColor(int32 Tier);
	/** Never null: unknown zones use the default (contested) rules. */
	static const FLOZoneRow& FindZone(FName Id);
	static int32 GetItemValue(const FLOItemInstance& Item);
};
