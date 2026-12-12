// LAST OUT - server rules: sessions, incidents, death, extraction, travel handoff and trade.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/GameStateBase.h"
#include "Core/LOTypes.h"
#include "LOGameMode.generated.h"

class ALOCharacter;
class ALOLootContainer;
class ALOPlayerController;
class ALOPlayerState;
class ALOPlot;
class ALOPlotStation;
class ALOTerritory;
class ALOVehicle;
class ULOWorldSubsystem;

UCLASS()
class LAST_OUT_API ALOGameState : public AGameStateBase
{
	GENERATED_BODY()

public:
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& Out) const override;

	/** Unique per server run. A fresh instance always has a different id. */
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Last Out") FGuid InstanceId;
};

UCLASS()
class LAST_OUT_API ALOGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	ALOGameMode();

	virtual void InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage) override;
	virtual void InitGameState() override;
	virtual void PreLogin(const FString& Options, const FString& Address, const FUniqueNetIdRepl& UniqueId, FString& ErrorMessage) override;
	virtual FString InitNewPlayer(APlayerController* NewPlayer, const FUniqueNetIdRepl& UniqueId, const FString& Options, const FString& Portal) override;
	virtual void Logout(AController* Exiting) override;
	virtual AActor* ChoosePlayerStart_Implementation(AController* Player) override;
	virtual bool ShouldSpawnAtStartSpot(AController* Player) override { return false; }
	virtual bool PlayerCanRestart_Implementation(APlayerController* Player) override;
	virtual void BeginPlay() override;

	const FGuid& GetInstanceId() const { return InstanceId; }

	/** Blueprint subclass to spawn for dropped loot, so its look can be replaced. */
	UPROPERTY(EditDefaultsOnly, Category = "Last Out") TSubclassOf<ALOLootContainer> ContainerClass;

	// Roles
	void RequestMask(ALOPlayerController* PC, bool bWantMask);
	void UseDutyTerminal(ALOPlayerController* PC);

	void Social(ALOPlayerController* PC, uint8 Action, const FString& Target, const FString& Extra);
	void GoOnDuty(ALOPlayerController* PC, int32 Rank);
	void BuyTicket(ALOPlayerController* PC, int32 Rank);
	/** Everything the suspect would have dropped goes straight into the shift pay pool. */
	void Arrest(ALOPlayerController* Officer, ALOCharacter* Suspect);
	/** Officer leaves the shift: evidence is handed in and personal gear returned. */
	void EndShift(ALOPlayerController* PC);

	// Raids
	/** Silent: the alarm is cut, so BLUEFOR only hear about it once loot is taken. */
	void BeginIncident(ALOPlayerState* PS, const FText& ObjectiveName, const FVector& Location, bool bSilent = false);
	void AddHeat(ALOPlayerState* PS, float Amount);
	void ReportSighting(ALOPlayerState* PS, const FVector& Location);
	void Fence(ALOPlayerController* PC, const FGuid& SaleId);
	/** Smuggler's van: every cargo case in the bag, for residents, paid as a cash pile. */
	void Smuggle(ALOPlayerController* PC, const FGuid& SaleId);
	void UseItem(ALOPlayerController* PC, const FGuid& ItemId);
	void ScheduleIncidentEnd(ALOPlayerState* PS);
	/** A vault drill was started: every player hears about it, and BLUEFOR gets the alert even if the alarm box was cut. */
	void VaultAlarm(AActor* Door, ALOPlayerState* PS, const FText& Place);
	/** An officer took the drill off a vault door. */
	void VaultDrillPulled(AActor* Door, ALOPlayerState* Officer, ALOPlayerState* Driller);
	/** An alarm goes off at Source: a bell there (unless bBell is false) and an alert for everyone nearby, or for the
	 *  whole server. Ringing again from the same Source refreshes it. RingSeconds > 0 ends it by itself. */
	void SoundAlarm(AActor* Source, const FText& Title, const FVector& Location, bool bServerWide, float RingSeconds, bool bBell = true);
	void ClearAlarm(AActor* Source);
	/** Rolls a raid's loot into Into (the spot's grid), then heat and the alert. */
	void GrantRaidLoot(ALOPlayerState* PS, FName ObjectiveId, const FVector& Location, FLOInventoryData& Into, float PickScale = 1.f);
	/** Adds to a container grid, which grows a row at a time to fit. */
	static void AddGrowing(FLOInventoryData& Into, FLOItemInstance Item);
	/** Who may take from a loot spot's grid (masked Raiders) or a dropped bag (anyone but Settlers, and its dropper). */
	static bool CanLootFrom(const ALOPlayerState* PS, const AActor* Source);
	/** Loot page: one item between the source's grid and the bag (bStore puts contested goods back). */
	void MoveLootItem(ALOPlayerController* PC, AActor* Source, const FGuid& ItemId, bool bStore);
	void LootAll(ALOPlayerController* PC, AActor* Source);
	/** One move; false when refused (bTell: say why). */
	bool MoveLoot(ALOPlayerController* PC, AActor* Source, const FGuid& ItemId, bool bStore, bool bTell);
	/** Drops a whole stack from the bag at the player's feet (into their own bag nearby, if there is one). */
	void DropCarried(ALOPlayerController* PC, const FGuid& ItemId);

	// Combat and death
	static bool CanDamage(const ALOPlayerState* Attacker, const ALOPlayerState* Victim);
	void HandleDeath(ALOCharacter* Character);
	/** A vehicle drove into someone. Settlers never do damage this way, but they answer for it. */
	void RunOver(ALOVehicle* Vehicle, ALOCharacter* Victim);

	// Gear and the unlock tree
	void Research(ALOPlayerController* PC, FName UnlockId);
	void BuyGear(ALOPlayerController* PC, const FGuid& PurchaseId, FName UnlockId);

	ALOLootContainer* DropItems(TArray<FLOItemInstance> Items, const FVector& Location, FName ZoneId);

	// Money: laundering desk, bank counter, ATMs (LOGameModeMoney.cpp)
	void OpenMoney(ALOPlayerController* PC, ELOMoneyPlace Place);
	/** Action is an ELOMoneyAction. Amount <= 0 means all. */
	void Money(ALOPlayerController* PC, uint8 Action, int64 Amount);
	/** Cash Stash at the safe area terminal. Action is an ELOStashAction; Amount <= 0 means all of it (or as much as fits). */
	void CashStash(ALOPlayerController* PC, uint8 Action, int64 Amount);
	/** One roulette spin. Bet is an ELORouletteBet. */
	void Roulette(ALOPlayerController* PC, uint8 Bet, int32 Pick, int64 Stake);
	/** One trade at the barter door. */
	void Barter(ALOPlayerController* PC, int32 Deal);
	/** Hair and clothes from a house wardrobe the player may use. */
	void Wardrobe(ALOPlayerController* PC, int32 Style);
	/** Claims an Operation Board reward at a house board the player may use. */
	void ClaimBoard(ALOPlayerController* PC, int32 Step);
	/** One blackjack move at a blackjack table. Action is an ELOBlackjackAction. */
	void Blackjack(ALOPlayerController* PC, uint8 Action, int64 Stake);
	/** Counts a lifetime feat for the Operation Board. */
	void AddFeat(ALOPlayerState* PS, FName Feat, int64 By = 1);

	// Outskirts, see LOGameModeWorld.cpp
	void ViewPlot(ALOPlayerController* PC, ALOPlot* Plot);
	void PlotAction(ALOPlayerController* PC, uint8 Action, FName Arg, const FGuid& ItemId, const FString& Target);
	void StartBreach(ALOCharacter* User, ALOPlotStation* Door);
	void FinishBreach(ALOPlayerController* PC, ALOPlotStation* Door);
	void StealFromPlot(ALOPlayerController* PC, ALOPlot* Plot);
	void CleanHaul(ALOPlayerController* PC);
	void UseTerritory(ALOPlayerController* PC, ALOTerritory* Territory);
	void RequestVehicle(ALOPlayerController* PC, FName Kind, bool bBuy);
	void MoveTrunkItem(ALOPlayerController* PC, ALOVehicle* Vehicle, const FGuid& ItemId, bool bStore);
	void CollectDeliveries(ALOPlayerController* PC);

	// Extraction, travel and trade
	void CompleteExtraction(ALOPlayerController* PC);
	void ReturnAsSettler(ALOPlayerController* PC);
	void Sell(ALOPlayerController* PC, const FGuid& SaleId, const TArray<FGuid>& ItemIds);
	void ClaimKit(ALOPlayerController* PC);
	void MoveLockerItem(ALOPlayerController* PC, const FGuid& ItemId, bool bStore);
	void TravelTo(ALOPlayerController* PC, FName Destination);

private:
	struct FLORinging
	{
		FGuid Id;
		TWeakObjectPtr<AActor> Bell;
		FTimerHandle Timer;
		bool bServerWide = false;
	};
	TMap<TWeakObjectPtr<AActor>, FLORinging> RingingAlarms;

	/** Alive and standing at an actor of this class. Used by every request that a menu sends. */
	bool IsAt(const ALOPlayerController* PC, UClass* ActorClass) const;
	/** At a safe area terminal or on a plot this player may use: research and normal prices. */
	bool IsAtHomeTrader(const ALOPlayerController* PC) const;
	void AddOffence(ALOPlayerState* PS);
	void TickCell(ALOPlayerState* PS);
	/** Saves, releases the profile, then sends the client to another server. */
	bool Handoff(ALOPlayerController* PC, const FString& Address, bool bReturning);
	static FString ResolvePlayerKey(const FString& Options);
	bool IsKeyConnected(const FString& Key) const;

	TArray<ALOPlayerState*> GetOtherOfficers(const ALOPlayerState* PS) const;
	void PayShares(const TArray<ALOPlayerState*>& Officers, int64 Share);
	void ScheduleRespawn(AController* Controller);
	/** What a death or arrest takes from this player in their current zone. */
	TArray<FLOItemInstance> TakeCarried(ALOPlayerState* PS, bool bIncludeSecured);
	static bool LosesSecured(const ALOPlayerState* PS);
	/** Evidence to pending salary, shared with everyone on duty. */
	bool HandIn(ALOPlayerController* PC, bool bForce);
	void CollectSalary(ALOPlayerController* PC);
	/** Issued gear removed, personal gear back, role Settler. */
	void LeaveDuty(ALOPlayerState* PS);
	/** Timer ran out: shift ends and the player goes to the map screen. */
	void ExpireShift(ALOPlayerController* PC);
	void TickShift(ALOPlayerState* PS);

	void SendAlert(const FLORaidAlert& Alert);
	void ResolveIncident(ALOPlayerState* PS);
	bool AddMoney(ALOPlayerState* PS, int64 Amount, FName Kind, FString& OutError, bool bForce);
	ULOWorldSubsystem* GetWorldStore() const;
	void RefreshPlotView(ALOPlayerState* PS);
	void NotifyPlotCrew(const ALOPlot* Plot, const FText& Message);
	/** bKeyBox: taken from a garage key box, so the taker need not own it. */
	void SpawnVehicleFor(ALOPlayerController* PC, FName Kind, const FTransform& At, bool bKeyBox = false);
	void TickWorld();
	/** Removes contested (and optionally secured) goods from the player and puts them in one container. */
	void DropCarried(ALOPlayerState* PS, bool bIncludeSecured, const FVector& Location);
	void FinishMask(TWeakObjectPtr<ALOPlayerController> PC);
	void TickHeat(ALOPlayerState* PS);
	void TickSecond();
	void CloseAllSessions();
	void Respawn(TWeakObjectPtr<AController> Controller);

	// State service (-LOState=, see LAST_OUT_SERVER_DESIGN.md)
	void RegisterWithState();
	void BeatState();
	/** Asks the State for a copy of Location and hands the player over. Retries while a copy starts. bBackHere: on failure, respawn here. */
	void TravelViaState(TWeakObjectPtr<ALOPlayerController> PC, FString Location, TArray<FString> Avoid, bool bReturning, bool bBackHere, int32 Attempt);
	FString StateId;
	int32 StateCap = 0;
	bool bStateRegistered = false;
	bool bStateCallInFlight = false;
	TSet<FString> StateTravelling;

	FGuid InstanceId;
	/** Named server this process belongs to (-LOWorld=). Empty for crime instances, which take players from every server. */
	FString WorldName;
	FString FreshInstanceAddress;
	/** TEST MATCHMAKING: the address clients use for this server (-LOSelf=ip:port). */
	FString SelfAddress;
	TMap<FGuid, FLORaidAlert> ActiveAlerts;
	float ShiftSeconds = 3600.f;
	float ShiftWarningSeconds = 300.f;
	float CellSeconds = 60.f;
	FTimerHandle SecondTimer;
	int32 Seconds = 0;
	int32 GuestCount = 0;
};
