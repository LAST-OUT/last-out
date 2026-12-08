// LAST OUT - placeable world actors. Blueprint subclasses only need to swap the meshes.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Core/LOTypes.h"
#include "Interaction/LOInteraction.h"
#include "LOWorldActors.generated.h"

class UBoxComponent;
class UPointLightComponent;
class UStaticMeshComponent;
class ULOBodyComponent;
class ALOVaultDoor;
class ALOPlayerState;
class UStaticMesh;
class UTextRenderComponent;

/** Box that assigns a zone row to everyone inside it. Highest priority wins. */
UCLASS()
class LAST_OUT_API ALOZoneVolume : public AActor
{
	GENERATED_BODY()

public:
	ALOZoneVolume();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Last Out") TObjectPtr<UBoxComponent> Box;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Last Out") FName ZoneId;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Last Out") int32 Priority = 0;

	static FName GetZoneAt(const UWorld* World, const FVector& Location);
};

/** Shared base: mesh, floating sign and status light. */
UCLASS(Abstract)
class LAST_OUT_API ALOInteractableActor : public AActor, public ILOInteractable
{
	GENERATED_BODY()

public:
	ALOInteractableActor();

	virtual FText GetInteractPrompt(const ALOCharacter* User) const override { return FText::GetEmpty(); }
	virtual bool CanInteract(const ALOCharacter* User, FText& OutReason) const override { return false; }
	virtual void OnInteractCompleted(ALOCharacter* User) override {}
	/** Header of the interaction prompt: the object's name. Defaults to the floating sign. */
	virtual FText GetInteractTitle() const;
	/** Goods inside that a player moves item by item on the Loot page (a looted shelf, a dropped bag). Null: none. */
	virtual FLOInventoryData* GetLootContents() { return nullptr; }
	const FLOInventoryData* GetLootContents() const { return const_cast<ALOInteractableActor*>(this)->GetLootContents(); }

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Last Out") TObjectPtr<UStaticMeshComponent> Mesh;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Last Out") TObjectPtr<UTextRenderComponent> Sign;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Last Out") TObjectPtr<UPointLightComponent> StatusLight;

	/** What players see. Mesh stays as the collision and interaction shape, and is only drawn when this is empty. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Last Out") TSoftObjectPtr<UStaticMesh> ArtMesh;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Last Out") TObjectPtr<UStaticMeshComponent> Art;
	/** Optional dressing on the art (chips on a casino table). Looks only, no collision. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Last Out") TObjectPtr<UStaticMeshComponent> Dressing;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Last Out") TSoftObjectPtr<UStaticMesh> DressingMesh;
	virtual void OnConstruction(const FTransform& Transform) override;

protected:
	/** Name of a mesh in /Game/LastOut/Meshes. */
	void SetArtName(const TCHAR* Name);
	/** Dressing: a mesh in /Game/LastOut/Meshes placed relative to the art. */
	void SetDressing(const TCHAR* Name, const FTransform& At);
	void ApplyArt();
};

UCLASS()
class LAST_OUT_API ALOSupplyTarget : public ALOInteractableActor
{
	GENERATED_BODY()

public:
	ALOSupplyTarget();
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& Out) const override;
	virtual void BeginPlay() override;

	virtual FText GetInteractPrompt(const ALOCharacter* User) const override;
	virtual FText GetInteractTitle() const override;
	virtual bool CanInteract(const ALOCharacter* User, FText& OutReason) const override;
	virtual FLOInventoryData* GetLootContents() override { return &Contents; }
	virtual float GetInteractSeconds() const override;
	virtual float GetInteractSecondsFor(const ALOCharacter* User) const override;
	virtual void OnInteractStarted(ALOCharacter* User) override;
	virtual void OnInteractCancelled(ALOCharacter* User) override;
	virtual void OnInteractCompleted(ALOCharacter* User) override;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Last Out") FName ObjectiveId;
	/** A major target (the data center, the bunker vault): its alarm is heard by the whole server. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Last Out") bool bServerAlarm = false;
	/** Candelas. Lower it indoors. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Last Out") float StatusBrightness = 12.f;
	/** One of the many building fill spots (Tools/lo_loot_spots.py): sent only to players nearby and no status light, so
	 *  thousands of them cost little. Landmark spots stay always relevant (the tests and alerts find them from afar). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Last Out") bool bNearbyOnly = false;
	/** Key item used up to open this (green Storeroom Key, purple Strongroom Key, gold Vault Key). None = no key. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Last Out") FName RequiredKey;
	/** A safe: refuses unless the raider carries a Yard Drill (not used up). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Last Out") bool bNeedsDrill = false;
	/** Cannot be raided until this vault door is open. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Last Out") TObjectPtr<ALOVaultDoor> LockedBy;
	/** For a vault door this means open. */
	UPROPERTY(ReplicatedUsing = OnRep_State, BlueprintReadOnly, Category = "Last Out") bool bDepleted = false;
	/** What the last raid turned up and nobody has taken yet; emptied on restock. */
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Last Out") FLOInventoryData Contents;
	/** Opening it again after the raid: only a look through what is left. */
	bool IsSearch() const;
	UPROPERTY(ReplicatedUsing = OnRep_State, BlueprintReadOnly, Category = "Last Out") TObjectPtr<ALOCharacter> ActiveRaider;
	/** A restock left it picked clean (the row's PickedOverChance); it rolls again at the next one. */
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Last Out") bool bPickedOver = false;

protected:
	UFUNCTION() virtual void OnRep_State();
	virtual void Restock();
	/** Server: RestockSeconds, or a random 0.75..1.5 of it when the row asks. */
	float RestockDelay(float Fallback) const;
	FTimerHandle RestockTimer;
	/** Server: when each player (by player id) last raided this spot, for the row's RepeatSeconds. */
	TMap<int32, double> LastRaidBy;
};

/**
 * Bank vault door. A masked Raider carrying a Yard Drill places it on the door; the drill then runs on its own for the
 * objective's RaidSeconds, and starting it sets off an alarm the whole city hears. BLUEFOR can take the drill off.
 * Swings on the side towards its local -Y, and waits for the room to be empty before closing.
 */
UCLASS()
class LAST_OUT_API ALOVaultDoor : public ALOSupplyTarget
{
	GENERATED_BODY()

public:
	ALOVaultDoor();
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& Out) const override;
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual FText GetInteractPrompt(const ALOCharacter* User) const override;
	virtual bool CanInteract(const ALOCharacter* User, FText& OutReason) const override;
	virtual float GetInteractSecondsFor(const ALOCharacter* User) const override;
	virtual void OnInteractStarted(ALOCharacter* User) override;
	virtual void OnInteractCancelled(ALOCharacter* User) override;
	virtual void OnInteractCompleted(ALOCharacter* User) override;

	/** Nobody may be this close when it closes. */
	UPROPERTY(EditAnywhere, Category = "Last Out") float ClearRadius = 750.f;
	/** Server time (game state clock) the drill finishes; 0 = no drill on the door. */
	UPROPERTY(ReplicatedUsing = OnRep_State, BlueprintReadOnly, Category = "Last Out") double DrillEndTime = 0.0;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Last Out") TObjectPtr<UStaticMeshComponent> DrillArt;

	bool IsDrilling() const { return DrillEndTime > 0.0; }
	/** Seconds until the drill is through, on any machine. */
	float DrillSecondsLeft() const;
	/** Key room doors open with a key instead. */
	virtual bool UsesPlacedDrill() const { return true; }
	/** Pictures only: shows the drill running, locally. */
	void PreviewDrill(double EndTime = 1.0e9) { DrillEndTime = EndTime; OnRep_State(); }

protected:
	virtual void OnRep_State() override;
	virtual void Restock() override;
	void OpenDoor(ALOPlayerState* PS);
	void FinishDrill();
	void UpdateDrillSound();
	float Angle = 0.f;
	FTimerHandle DrillTimer;
	TWeakObjectPtr<ALOPlayerState> DrillOwner;
	UPROPERTY(Transient) TObjectPtr<class UAudioComponent> DrillSound;
	UPROPERTY(Transient) TObjectPtr<class UAudioComponent> AlarmSound;
};

/**
 * Key room door in the Underworks: a masked Raider unlocks it with a green, purple or gold key (RequiredKey).
 * The key stays in the lock. The room's targets have LockedBy set to this door; it relocks once the room is empty.
 */
UCLASS()
class LAST_OUT_API ALOKeyDoor : public ALOVaultDoor
{
	GENERATED_BODY()

public:
	ALOKeyDoor();
	virtual FText GetInteractPrompt(const ALOCharacter* User) const override;
	virtual void OnInteractCompleted(ALOCharacter* User) override;
	virtual bool UsesPlacedDrill() const override { return false; }
};

UCLASS()
class LAST_OUT_API ALOLootContainer : public ALOInteractableActor
{
	GENERATED_BODY()

public:
	ALOLootContainer();
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& Out) const override;

	virtual FText GetInteractPrompt(const ALOCharacter* User) const override;
	virtual bool CanInteract(const ALOCharacter* User, FText& OutReason) const override;
	virtual float GetInteractSeconds() const override { return 1.f; }
	virtual void OnInteractCompleted(ALOCharacter* User) override;
	virtual FLOInventoryData* GetLootContents() override { return &Contents; }

	/** Adds to what is inside; the grid grows to fit. */
	void AddItems(TArray<FLOItemInstance>&& InItems);
	/** Moves the contents out, leaving the container empty, so nothing can be taken twice. */
	TArray<FLOItemInstance> TakeAll();
	int32 Num() const { return Contents.Items.Num(); }

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Last Out") FLOInventoryData Contents;
	/** Who dropped it on purpose: their own drops merge into it, and they may open it anywhere (replicated so the
	 *  client's prompt agrees, a Settler in a safe zone included). */
	UPROPERTY(Replicated) TObjectPtr<APlayerState> Dropper;
};

UCLASS()
class LAST_OUT_API ALOExtractionPoint : public ALOInteractableActor
{
	GENERATED_BODY()

public:
	ALOExtractionPoint();

	virtual FText GetInteractPrompt(const ALOCharacter* User) const override;
	virtual bool CanInteract(const ALOCharacter* User, FText& OutReason) const override;
	virtual float GetInteractSeconds() const override { return ExtractSeconds; }
	virtual float GetInteractRange() const override { return 350.f; }
	virtual void OnInteractCompleted(ALOCharacter* User) override;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Last Out") float ExtractSeconds = 8.f;
};

UCLASS()
class LAST_OUT_API ALODutyTerminal : public ALOInteractableActor
{
	GENERATED_BODY()

public:
	ALODutyTerminal();

	virtual FText GetInteractPrompt(const ALOCharacter* User) const override;
	virtual bool CanInteract(const ALOCharacter* User, FText& OutReason) const override;
	virtual float GetInteractSeconds() const override { return 1.f; }
	virtual void OnInteractCompleted(ALOCharacter* User) override;
};

UCLASS()
class LAST_OUT_API ALOMarketTerminal : public ALOInteractableActor
{
	GENERATED_BODY()

public:
	ALOMarketTerminal();

	virtual FText GetInteractPrompt(const ALOCharacter* User) const override;
	virtual bool CanInteract(const ALOCharacter* User, FText& OutReason) const override;
	virtual void OnInteractCompleted(ALOCharacter* User) override;
};

/** Living Core medical post. Heals anyone who is not hot. */
UCLASS()
class LAST_OUT_API ALOMedicalPost : public ALOInteractableActor
{
	GENERATED_BODY()

public:
	ALOMedicalPost();

	virtual FText GetInteractPrompt(const ALOCharacter* User) const override;
	virtual bool CanInteract(const ALOCharacter* User, FText& OutReason) const override;
	virtual float GetInteractSeconds() const override { return 3.f; }
	virtual void OnInteractCompleted(ALOCharacter* User) override;
};

/** Black Perch starter NPC. Gives the first kit and points the way. */
UCLASS()
class LAST_OUT_API ALORook : public ALOInteractableActor
{
	GENERATED_BODY()

public:
	ALORook();
	virtual void PostInitializeComponents() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Last Out") TObjectPtr<ULOBodyComponent> Person;

	virtual FText GetInteractPrompt(const ALOCharacter* User) const override;
	virtual bool CanInteract(const ALOCharacter* User, FText& OutReason) const override { return true; }
	virtual void OnInteractCompleted(ALOCharacter* User) override;
};

/** Opens the player's own small locker. Every locker shows the same personal contents. */
/** City gear shop. No unlocks needed, but it charges for that. */
UCLASS()
class LAST_OUT_API ALOOutfitter : public ALOInteractableActor
{
	GENERATED_BODY()

public:
	ALOOutfitter();
	virtual FText GetInteractPrompt(const ALOCharacter* User) const override;
	virtual bool CanInteract(const ALOCharacter* User, FText& OutReason) const override;
	virtual void OnInteractCompleted(ALOCharacter* User) override;
};

/** Where reckless drivers cool off. Put it on the floor in the middle of a closed room. */
UCLASS()
class LAST_OUT_API ALOHoldingCell : public AActor
{
	GENERATED_BODY()

public:
	ALOHoldingCell();
	/** Anyone serving time further away than this is put back. */
	UPROPERTY(EditAnywhere, Category = "Last Out") float Radius = 420.f;
};

UCLASS()
class LAST_OUT_API ALOLocker : public ALOInteractableActor
{
	GENERATED_BODY()

public:
	ALOLocker();

	virtual FText GetInteractPrompt(const ALOCharacter* User) const override;
	virtual bool CanInteract(const ALOCharacter* User, FText& OutReason) const override;
	virtual void OnInteractCompleted(ALOCharacter* User) override;
};

/** Bank counter (open an account, withdraw) or a cash machine (withdraw). Clean money only. */
UCLASS()
class LAST_OUT_API ALOMoneyTerminal : public ALOInteractableActor
{
	GENERATED_BODY()

public:
	ALOMoneyTerminal();
	virtual void OnConstruction(const FTransform& Transform) override;
	virtual FText GetInteractPrompt(const ALOCharacter* User) const override;
	virtual bool CanInteract(const ALOCharacter* User, FText& OutReason) const override;
	virtual void OnInteractCompleted(ALOCharacter* User) override;

	/** True: the bank counter. False: an ATM. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Last Out") bool bBank = false;
};

/** Steel door with a slot behind Black Perch's station hall: trades goods plus cash for heist tools. */
UCLASS()
class LAST_OUT_API ALOBarterDoor : public ALOInteractableActor
{
	GENERATED_BODY()

public:
	ALOBarterDoor();
	virtual FText GetInteractPrompt(const ALOCharacter* User) const override;
	virtual bool CanInteract(const ALOCharacter* User, FText& OutReason) const override;
	virtual void OnInteractCompleted(ALOCharacter* User) override;
};

/** Roulette table in Black Perch: exchange cash for chips and play. */
UCLASS()
class LAST_OUT_API ALORouletteTable : public ALOInteractableActor
{
	GENERATED_BODY()

public:
	ALORouletteTable();
	virtual FText GetInteractPrompt(const ALOCharacter* User) const override;
	virtual bool CanInteract(const ALOCharacter* User, FText& OutReason) const override;
	virtual void OnInteractCompleted(ALOCharacter* User) override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

protected:
	/** Counts plays; every change spins the wheel hard on every client. */
	UPROPERTY(ReplicatedUsing = OnRep_Spins) uint8 Spins = 0;
	UFUNCTION() void OnRep_Spins() { SpinSpeed = 420.f; }
	/** Wheel turn rate in degrees a second; eases back to an idle turn. */
	float SpinSpeed = 24.f;
};

/** Blackjack table in Black Perch. Chips can be exchanged here too. */
UCLASS()
class LAST_OUT_API ALOBlackjackTable : public ALORouletteTable
{
	GENERATED_BODY()

public:
	ALOBlackjackTable();
	virtual FText GetInteractPrompt(const ALOCharacter* User) const override;
	virtual void OnInteractCompleted(ALOCharacter* User) override;
};

UCLASS()
class LAST_OUT_API ALOTravelTerminal : public ALOInteractableActor
{
	GENERATED_BODY()

public:
	ALOTravelTerminal();

	virtual FText GetInteractPrompt(const ALOCharacter* User) const override;
	virtual bool CanInteract(const ALOCharacter* User, FText& OutReason) const override;
	virtual void OnInteractCompleted(ALOCharacter* User) override;
};
