// LAST OUT - persistent player profile, storage interface and settlement rules.
#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Core/LOTypes.h"
#include "LOProfile.generated.h"

USTRUCT()
struct FLOTransaction
{
	GENERATED_BODY()

	UPROPERTY() FGuid Id;
	UPROPERTY() FName Kind;
	UPROPERTY() int64 Amount = 0;
	UPROPERTY() int32 ItemCount = 0;
};

/** One lifetime counter for the Operation Board (raids, drills, time served...). */
USTRUCT()
struct FLOFeat
{
	GENERATED_BODY()

	UPROPERTY() FName Id;
	UPROPERTY() int64 Value = 0;
};

USTRUCT()
struct FLOProfile
{
	GENERATED_BODY()

	UPROPERTY() FString PlayerKey;
	/** Optimistic concurrency: a save only succeeds on top of the revision it was read from. */
	UPROPERTY() int32 Revision = 0;

	UPROPERTY() int64 Currency = 0;
	UPROPERTY() int32 CompletedExtractions = 0;
	/** Secured goods only. Contested loot and faction issue never reach this struct. */
	UPROPERTY() TArray<FLOItemInstance> Items;
	UPROPERTY() FLOItemInstance Backpack;

	/** Personal starter locker. Never shared with a party or clan. */
	UPROPERTY() TArray<FLOItemInstance> Locker;
	UPROPERTY() bool bStarterKitClaimed = false;

	/** Personal gear put away while on duty. Saved, so a crash on duty cannot lose it. */
	UPROPERTY() TArray<FLOItemInstance> StowedItems;
	UPROPERTY() FLOItemInstance StowedBackpack;
	/** Earned on shift, waiting at a duty terminal. Must be collected before the next shift. */
	UPROPERTY() int64 PendingSalary = 0;
	UPROPERTY() TArray<FLOItemInstance> PendingSalaryItems;
	/** Deployments left per BLUEFOR rank. Index 0 (Rookie) is free and ignored. */
	UPROPERTY() TArray<int32> RankTickets;
	int32 GetTickets(int32 Rank) const { return RankTickets.IsValidIndex(Rank) ? RankTickets[Rank] : 0; }
	/** Vehicles bought, by id. */
	UPROPERTY() TArray<FName> Vehicles;
	/** Researched nodes of the unlock tree. */
	UPROPERTY() TArray<FName> Unlocks;
	/** Highest district tier this player has a usable home in. Refreshed while they are in the Outskirts. */
	UPROPERTY() int32 HomeTier = 0;
	/** Locked in the holding cell until then. Saved, so leaving does not shorten it. */
	UPROPERTY() FDateTime CellUntil = FDateTime(0);
	/** The named server this player lives on. Set by the first one they join. */
	UPROPERTY() FString HomeWorld;
	/** Trunk goods secured by an extraction, waiting at any locker. */
	UPROPERTY() TArray<FLOItemInstance> Deliveries;
	/** Look chosen in the main menu. */
	UPROPERTY() int32 Body = 0;
	UPROPERTY() int32 Skin = 0;
	UPROPERTY() int32 Mark = 0;
	/** FLOStyle::Pack(). 0 = everything picked from the seed. */
	UPROPERTY() int32 Style = 0;

	/** Money. Currency is cash in hand: a criminal who is arrested loses part of it. Bank is clean and safe. */
	UPROPERTY() int64 Bank = 0;
	UPROPERTY() bool bBankAccount = false;
	/** Laundering desk: dirty cash waiting, clean cash ready, and when it was last counted. */
	UPROPERTY() int64 WashDirty = 0;
	UPROPERTY() int64 WashClean = 0;
	UPROPERTY() FDateTime WashUpdated = FDateTime(0);
	/** Machine level of the desk last used (0 = no machines). Sets the speed. */
	UPROPERTY() int32 WashLevel = 0;
	/** Cash Stash with Rook in Black Perch: cash kept out of reach of arrests, in $25k stacks; rows open with upgrades. */
	UPROPERTY() int64 Stash = 0;
	UPROPERTY() int32 StashRows = 1;
	/** Casino chips, bought with cash at the roulette table in Black Perch. Seized like cash. */
	UPROPERTY() int64 Chips = 0;
	/** Operation Board: lifetime feats and the cosmetics they paid. Both are kept through a wipe. */
	UPROPERTY() TArray<FLOFeat> Feats;
	UPROPERTY() TArray<FName> Cosmetics;
	/** Board mask worn when masked up (a Mask* cosmetic), or none for the plain mask. */
	UPROPERTY() FName WornMask;
	/** Other board rewards on show: at most one of each kind (Charm, Patch, Tattoo, Livery). */
	UPROPERTY() TArray<FName> WornExtras;
	/** The tattoo picked at the end of the intake cutscene, given once as a Patch cosmetic. None until picked. */
	UPROPERTY() FName IntakeTattoo;

	bool HasSalary() const { return PendingSalary > 0 || !PendingSalaryItems.IsEmpty(); }

	/** Every extraction and sale ever applied. This is what makes retries harmless. */
	UPROPERTY() TArray<FLOTransaction> Ledger;
	/** Item ids already secured once. */
	UPROPERTY() TArray<FGuid> SettledItems;

	/** Which server instance currently owns this profile, and until when. */
	UPROPERTY() FGuid SessionInstance;
	UPROPERTY() FDateTime SessionExpiry = FDateTime(0);

	/** Return-as-Settler handoff. */
	UPROPERTY() FGuid TravelTicket;
	UPROPERTY() FGuid LastExtractionInstance;
	/** TEST MATCHMAKING: lets a travel terminal avoid sending the player back to the instance they robbed. */
	UPROPERTY() FString LastExtractionAddress;

	const FLOTransaction* FindTransaction(const FGuid& Id) const;
};

/** Replace this with a real backend for production. Save must be atomic per profile. */
class ILOProfileStore
{
public:
	virtual ~ILOProfileStore() = default;
	/** True with a default profile when the key has never been saved. False only on a storage error. */
	virtual bool Load(const FString& Key, FLOProfile& Out, FString& OutError) = 0;
	virtual bool Save(const FLOProfile& Profile, FString& OutError) = 0;
};

/** Pure rules, no engine state, so they can be unit tested. Both mutate only on success. */
namespace LOSettlement
{
	/** Secures contested items exactly once. Retrying an applied id is a successful no-op. */
	LAST_OUT_API bool Extract(FLOProfile& Profile, FLOInventoryData& Inventory, const FGuid& ExtractionId, const FGuid& InstanceId, int32& OutSecured);

	/** Sells extracted items exactly once. bCredit false leaves the payout off the profile (it is paid as a cash pile). Retrying an applied id returns the original payout and pays nothing. */
	LAST_OUT_API bool Sell(FLOProfile& Profile, FLOInventoryData& Inventory, const FGuid& SaleId, const TArray<FGuid>& ItemIds, float Rate, int64& OutPayout, FString& OutError, bool bCredit = true, bool* bOutRepeat = nullptr);

	/** Moves deliveries into the carried grid, as far as they fit. Returns how many moved. */
	LAST_OUT_API int32 CollectDeliveries(FLOProfile& Profile, FLOInventoryData& Inventory);

	/** Sells everything unsecured, exactly once. Retrying an applied id returns the original payout. */
	/** Cargo cases: what the smuggler's van buys. */
	LAST_OUT_API bool IsCargo(FName ItemId);
	/** True when Item may go into a trunk already holding Trunk: cargo cases count against the vehicle's Limit, anything else always fits here. */
	LAST_OUT_API bool CargoFits(const FLOInventoryData& Trunk, const FLOItemInstance& Item, int32 Limit);
	/** Sells every cargo case carried (hot or not, never equipped or police issue), exactly once. Never credits the profile: the payout is a cash pile. */
	LAST_OUT_API bool Smuggle(FLOProfile& Profile, FLOInventoryData& Inventory, const FGuid& SaleId, float Rate, int64& OutPayout, FString& OutError, bool* bOutRepeat = nullptr);
	LAST_OUT_API bool Fence(FLOProfile& Profile, FLOInventoryData& Inventory, const FGuid& SaleId, float Rate, FIntPoint BaseSize, int64& OutPayout, FString& OutError, bool bCredit = true, bool* bOutRepeat = nullptr);

	/** Moves one secured item between the carried grid and the personal locker. Changes nothing on failure. */
	LAST_OUT_API bool MoveLockerItem(FLOProfile& Profile, FLOInventoryData& Inventory, const FGuid& ItemId, bool bStore, FIntPoint LockerSize, FString& OutError);

	/** Gives the first kit once per profile. Changes nothing on failure. */
	LAST_OUT_API bool ClaimStarterKit(FLOProfile& Profile, FLOInventoryData& Inventory, const TArray<FLOLootEntry>& Kit, FString& OutError);

	/** Puts everything personal away before a shift, and brings it back afterwards. */
	LAST_OUT_API void StowPersonal(FLOProfile& Profile, FLOInventoryData& Inventory, FIntPoint BaseSize);
	LAST_OUT_API void RestorePersonal(FLOProfile& Profile, FLOInventoryData& Inventory, FIntPoint BaseSize);

	/** Turns carried evidence into pending salary. Each other officer on duty is owed OutShare; the rest goes to this profile. */
	LAST_OUT_API void HandInEvidence(FLOProfile& Profile, FLOInventoryData& Inventory, float Rate, int32 Officers, float LootChance, FIntPoint BaseSize, int64& OutShare);

	/** Same, for goods that go straight to the pool (an arrest). */
	LAST_OUT_API void LogEvidence(FLOProfile& Profile, TArray<FLOItemInstance> Evidence, float Rate, int32 Officers, float LootChance, int64& OutShare);

	/** Uses a ticket for the wanted rank and returns the rank actually deployed: Rookie when there is no ticket. */
	LAST_OUT_API int32 UseTicket(FLOProfile& Profile, int32 WantedRank);
	LAST_OUT_API void AddTicket(FLOProfile& Profile, int32 Rank);

	/** Pays pending salary once. Items that do not fit stay pending. */
	LAST_OUT_API void CollectSalary(FLOProfile& Profile, FLOInventoryData& Inventory, int64& OutMoney, int32& OutItems);

	/** Can this node be researched now? Shared with the menu. OutError says what is missing. */
	LAST_OUT_API bool CanResearch(FName Id, const TArray<FName>& Unlocks, int64 Currency, int32 HomeTier, int32 Extractions, FString& OutError);
	LAST_OUT_API bool Research(FLOProfile& Profile, FName Id, FString& OutError);

	/** Buys one copy of what a node opens. bCity: no unlock needed, higher price. Retrying an applied id buys nothing more. */
	LAST_OUT_API bool BuyGear(FLOProfile& Profile, FLOInventoryData& Inventory, const FGuid& PurchaseId, FName UnlockId, bool bCity, FString& OutError, float Rate = 1.f);
	/** Rate: extra price rate from where it is bought (an Armoury or Quartermaster near the house), 1 = none. */
	LAST_OUT_API int32 GetGearPrice(const FLOUnlockRow& Row, bool bCity, float Rate = 1.f);

	/** Copies what is allowed to persist from the live inventory into the profile. */
	LAST_OUT_API void SyncItems(FLOProfile& Profile, const FLOInventoryData& Inventory);
}

/**
 * Laundering, bank and ATMs (owner design, reference rounds 20 and 23):
 * dirty cash goes into the house desk, launders over time, Transfer sends it to the bank, ATMs pay it out as cash.
 * Pure rules, unit tested. Each returns false and changes nothing on failure.
 */
namespace LOMoney
{
	/** Opening an account at the bank counter. */
	constexpr int64 AccountPrice = 5000;
	/** Share of a criminal's cash seized on arrest. */
	constexpr float SeizeRate = 0.25f;
	/** Clean money per hour for a desk with this machine level: base 100k, then +35%, +100%, +300%. */
	LAST_OUT_API int64 RatePerHour(int32 MachineLevel);
	/** Counts what has been laundered since the last update. */
	LAST_OUT_API void Advance(FLOProfile& Profile, const FDateTime& Now);
	/** Seconds until the desk is empty, or 0. */
	LAST_OUT_API int64 SecondsLeft(const FLOProfile& Profile);
	/** Cash in hand into the desk. Amount <= 0 loads all of it. */
	LAST_OUT_API bool Load(FLOProfile& Profile, int64 Amount, int32 MachineLevel, const FDateTime& Now, FString& OutError);
	/** Clean money from the desk to the bank. */
	LAST_OUT_API bool Transfer(FLOProfile& Profile, const FDateTime& Now, int64& OutMoved, FString& OutError);
	/** Not while wanted: the bank will not serve a criminal. */
	LAST_OUT_API bool OpenAccount(FLOProfile& Profile, bool bWanted, FString& OutError);
	/** Bank to cash. Amount <= 0 takes it all. */
	LAST_OUT_API bool Withdraw(FLOProfile& Profile, int64 Amount, int64& OutTaken, FString& OutError);
	/** Takes the seized share of cash in hand (and of chips) and returns it. */
	LAST_OUT_API int64 Seize(FLOProfile& Profile);
}

/**
 * Cash Stash (owner reference: the hub keeper's list). Rook keeps cash in a grid of $25k stacks, six to a row.
 * One row is open to start; more rows are bought. Arrests never reach it. Pure rules, unit tested.
 */
namespace LOStash
{
	constexpr int64 StackSize = 25000;
	constexpr int32 RowCells = 6;
	constexpr int32 MaxRows = 4;
	inline int32 Rows(const FLOProfile& Profile) { return FMath::Clamp(Profile.StashRows, 1, MaxRows); }
	inline int64 Capacity(int32 InRows) { return int64(FMath::Clamp(InRows, 1, MaxRows)) * RowCells * StackSize; }
	/** Price of opening row number Rows + 1, or 0 when all rows are open. */
	LAST_OUT_API int64 NextRowPrice(int32 InRows);
	/** Cash in hand into the stash. Amount <= 0 puts in as much as fits. */
	LAST_OUT_API bool Deposit(FLOProfile& Profile, int64 Amount, int64& OutMoved, FString& OutError);
	/** Stash to cash in hand. Amount <= 0 takes it all. */
	LAST_OUT_API bool Take(FLOProfile& Profile, int64 Amount, int64& OutMoved, FString& OutError);
	/** Pays for the next row from cash in hand. */
	LAST_OUT_API bool AddRow(FLOProfile& Profile, int64& OutPrice, FString& OutError);
}

UENUM()
enum class ELOStashAction : uint8
{
	Deposit,
	Take,
	AddRow
};

UENUM()
enum class ELOMoneyAction : uint8
{
	Load,
	Transfer,
	OpenAccount,
	Withdraw,
	BuyChips,
	CashChips
};

/** Roulette bets. Number picks 0-36; Dozen picks 0, 1 or 2 (1-12, 13-24, 25-36). */
UENUM()
enum class ELORouletteBet : uint8
{
	Number,
	Red,
	Black,
	Odd,
	Even,
	Low,
	High,
	Dozen
};

/** One trade at the barter door: items plus cash in, one tool out. */
struct FLOBarterDeal
{
	FName Result;
	int32 Quantity = 1;
	TArray<TPair<FName, int32>> Inputs;
	int64 Cash = 0;
};

/** The barter door behind Black Perch's station hall: collected goods plus cash become heist tools. */
namespace LOBarter
{
	LAST_OUT_API const TArray<FLOBarterDeal>& Deals();
	/** Can this deal be made with what is carried? OutError names the first thing missing. */
	LAST_OUT_API bool CanMake(const FLOProfile& Profile, const FLOInventoryData& Inventory, int32 Deal, FString& OutError);
	/** Takes the inputs and the cash, gives the tool. Changes nothing on failure (including no room for the tool). */
	LAST_OUT_API bool Make(FLOProfile& Profile, FLOInventoryData& Inventory, int32 Deal, FString& OutError);
}

/** The roulette table in Black Perch: one green zero, 37 pockets. Pure rules; the server picks the pocket. */
namespace LOCasino
{
	constexpr int64 MinStake = 100;
	constexpr int64 MaxStake = 100000;
	LAST_OUT_API bool IsRed(int32 Pocket);
	LAST_OUT_API bool IsValidBet(ELORouletteBet Bet, int32 Pick);
	/** What a winning stake returns, stake included: 36 for a number, 3 for a dozen, 2 for an even-money bet, 0 when it loses. */
	LAST_OUT_API int32 Multiplier(ELORouletteBet Bet, int32 Pick, int32 Pocket);
	/** Cash to chips, one for one. Amount <= 0 changes all of it. */
	LAST_OUT_API bool Buy(FLOProfile& Profile, int64 Amount, int64& OutMoved, FString& OutError);
	/** Chips back to cash. Amount <= 0 cashes all of them. */
	LAST_OUT_API bool CashOut(FLOProfile& Profile, int64 Amount, int64& OutMoved, FString& OutError);
	/** Plays one spin with chips. OutReturned is what came back (0 on a loss). */
	LAST_OUT_API bool Spin(FLOProfile& Profile, ELORouletteBet Bet, int32 Pick, int64 Stake, int32 Pocket, int64& OutReturned, FString& OutError);
}

UENUM()
enum class ELOBlackjackAction : uint8
{
	Deal,
	Hit,
	Stand,
	Double
};

/** One blackjack hand. Cards are 0..51 (rank = card % 13: 0 ace, 1..9 two to ten, 10..12 faces); 255 is a card face down. */
USTRUCT()
struct FLOBlackjackHand
{
	GENERATED_BODY()

	UPROPERTY() TArray<uint8> Player;
	UPROPERTY() TArray<uint8> Dealer;
	UPROPERTY() int64 Stake = 0;
	/** Chips that came back when the hand ended (stake included); 0 on a loss. */
	UPROPERTY() int64 Returned = 0;
	UPROPERTY() bool bDone = true;
	UPROPERTY() bool bDoubled = false;
	/** Counts hands, so the client sees a new one even when the cards repeat. */
	UPROPERTY() int32 Round = 0;
};

/**
 * Blackjack at Black Perch, one deck shuffled for every hand. Dealer stands on all 17s, blackjack pays 3 to 2,
 * double on the first two cards, no split or insurance. Stakes come from casino chips. Pure rules, unit tested.
 */
namespace LOBlackjack
{
	/** Best total: aces count 11 unless that busts. */
	LAST_OUT_API int32 Value(const TArray<uint8>& Cards);
	LAST_OUT_API bool IsBlackjack(const TArray<uint8>& Cards);
	/** A fresh shuffled deck; cards are drawn from the end. */
	LAST_OUT_API void Shuffle(TArray<uint8>& Shoe, FRandomStream& Rng);
	/** Plays one action. Changes nothing on failure. */
	LAST_OUT_API bool Act(FLOProfile& Profile, FLOBlackjackHand& Hand, TArray<uint8>& Shoe, ELOBlackjackAction Action, int64 Stake, FRandomStream& Rng, FString& OutError);
	/** The hand as the player may see it: the dealer's second card face down until the hand ends. */
	LAST_OUT_API FLOBlackjackHand Shown(const FLOBlackjackHand& Hand);
}

/** One step of the Operation Board: reach Goal on Feat, then claim Reward (a permanent cosmetic) and Infamy. */
struct FLOBoardStep
{
	FName Id;
	/** NAME_None for the centre piece, which needs every other step claimed. */
	FName Feat;
	int64 Goal = 1;
	FName Reward;
	int32 Infamy = 1;
};

/** The Operation Board in every house: lifetime feats toward the biggest job, kept through wipes. */
namespace LOBoard
{
	/** Feat ids the server counts. */
	LAST_OUT_API extern const FName Raids, AlarmCuts, Drills, GoldRooms, Laundered, CellSeconds, CasinoWins, KeyRooms;
	LAST_OUT_API const TArray<FLOBoardStep>& Steps();
	LAST_OUT_API int64 Feat(const TArray<FLOFeat>& Feats, FName Id);
	LAST_OUT_API void AddFeat(FLOProfile& Profile, FName Id, int64 By);
	/** Progress toward the goal, 0..Goal. For the centre piece: claimed steps out of the others. */
	LAST_OUT_API int64 Progress(const TArray<FLOFeat>& Feats, const TArray<FName>& Cosmetics, int32 Step);
	LAST_OUT_API int64 Goal(int32 Step);
	LAST_OUT_API bool IsClaimed(const TArray<FName>& Cosmetics, int32 Step);
	/** Pays the reward once: the cosmetic is added and Infamy grows. Changes nothing on failure. */
	LAST_OUT_API bool Claim(FLOProfile& Profile, int32 Step, FString& OutError);
	/** Mask rewards can be worn: the mesh is SM_LO_<Id>. */
	LAST_OUT_API bool IsMask(FName Cosmetic);
	LAST_OUT_API FName MaskMesh(FName Cosmetic);
	/** Wears an owned mask, or the plain one for NAME_None. Changes nothing on failure. */
	LAST_OUT_API bool WearMask(FLOProfile& Profile, FName Cosmetic, FString& OutError);
	/** Charm, Patch, Tattoo or Livery from the reward's name; empty for masks and anything else. */
	LAST_OUT_API FString ExtraKind(FName Cosmetic);
	/** The worn reward of that kind, or None. */
	LAST_OUT_API FName Shown(const TArray<FName>& Worn, const TCHAR* Kind);
	/** Puts an owned charm, patch, tattoo or livery on show (replacing one of the same kind), or takes it off. */
	LAST_OUT_API bool ToggleExtra(FLOProfile& Profile, FName Cosmetic, FString& OutError);
	/** The tattoos offered at the end of the intake cutscene. Each is worn as a Patch: SM_LO_<Id>. */
	LAST_OUT_API const TArray<FName>& IntakeTattoos();
	/** Gives the picked intake tattoo once: owned, and worn unless a patch is already on show. False when the id is
	 *  not on offer or a tattoo was already given. */
	LAST_OUT_API bool GiveIntakeTattoo(FLOProfile& Profile, FName Id);
}

/** Server-side owner of the profile store and the session lease. */
UCLASS()
class LAST_OUT_API ULOProfileSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	/** Last moment saves still work. Players log out after this when a server or PIE session shuts down. */
	FSimpleMulticastDelegate OnShutdown;

	static bool IsValidKey(const FString& Key);

	/** Read-only check used before a login is accepted. */
	bool CanOpenSession(const FString& Key, const FGuid& InstanceId, FString& OutError);
	bool OpenSession(const FString& Key, const FGuid& InstanceId, FLOProfile& Out, FString& OutError);
	/** Fails if another instance owns the profile or it changed underneath us. Bumps Revision on success. */
	bool Commit(FLOProfile& Profile, const FGuid& InstanceId, FString& OutError);
	bool CloseSession(FLOProfile& Profile, const FGuid& InstanceId);

	static constexpr int32 LeaseSeconds = 40;

private:
	TUniquePtr<ILOProfileStore> Store;
};
