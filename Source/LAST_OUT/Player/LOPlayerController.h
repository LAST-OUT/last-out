// LAST OUT - input, client messages and player requests.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "Core/LOTypes.h"
#include "LOPlayerController.generated.h"

class SLOMenu;
class UInputAction;
class UInputMappingContext;
struct FInputActionValue;

enum class ELOMenuPage : uint8
{
	None,
	Inventory,
	Market,
	Settings,
	Extracted,
	Rook,
	Locker,
	Travel,
	ShiftOver,
	Duty,
	Fence,
	Crew,
	Plot,
	Storage,
	Workshop,
	Vehicles,
	Trunk,
	Unlocks,
	Outfitter,
	Codex,
	/** Laundering desk, bank counter or ATM: see MoneyPlace. */
	Money,
	/** The barter door in Black Perch. */
	Barter,
	/** House wardrobe: hair and clothes. */
	Wardrobe,
	/** House Operation Board: lifetime feats and rewards. */
	Board,
	/** Blackjack table in Black Perch. */
	Blackjack,
	/** Smuggler's van in the Outskirts: buys cargo cases. */
	Smuggler,
	/** Cash Stash with Rook in Black Perch. */
	Stash,
	/** House Plan board: furniture, containers and racks slotted into the house. */
	HousePlan,
	/** The whole map, on N. Drawn by the HUD. */
	Map
};

UCLASS()
class LAST_OUT_API ALOPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;
	virtual void SetupInputComponent() override;
	virtual void PlayerTick(float DeltaTime) override;

	// Server -> owner
	UFUNCTION(Client, Reliable) void ClientNotify(const FText& Message);
	UFUNCTION(Client, Reliable) void ClientRaidAlert(const FLORaidAlert& Alert);
	UFUNCTION(Client, Reliable) void ClientExtracted(int32 SecuredCount);
	UFUNCTION(Client, Reliable) void ClientOpenMarket();
	/** Page is an ELOMenuPage. */
	UFUNCTION(Client, Reliable) void ClientOpenPage(uint8 NewPage);
	/** Opens the money page for a desk, bank counter or ATM (an ELOMoneyPlace). */
	UFUNCTION(Client, Reliable) void ClientOpenMoney(uint8 Place);
	ELOMoneyPlace MoneyPlace = ELOMoneyPlace::Atm;
	UFUNCTION(Client, Reliable) void ClientSaleResult(FGuid SaleId, bool bOk, int64 Payout, const FText& Error);
	/** A shot of ours hit someone. Flags: 1 hit, 2 head, 4 kill. */
	UFUNCTION(Client, Unreliable) void ClientHitMarker(uint8 Flags);
	double HitMarkerTime = -10.0;
	uint8 HitMarkerFlags = 0;

	// Owner -> server
	UFUNCTION(Server, Reliable) void ServerRequestMask(bool bWantMask);
	UFUNCTION(Server, Reliable) void ServerMoveItem(FGuid ItemId, FIntPoint Pos, bool bRotated);
	UFUNCTION(Server, Reliable) void ServerEquipBackpack(FGuid ItemId);
	UFUNCTION(Server, Reliable) void ServerUnequipBackpack();
	UFUNCTION(Server, Reliable) void ServerEquipGear(FGuid ItemId, bool bWear);
	UFUNCTION(Server, Reliable) void ServerResearch(FName UnlockId);
	UFUNCTION(Server, Reliable) void ServerBuyGear(FGuid PurchaseId, FName UnlockId);
	UFUNCTION(Server, Reliable) void ServerReturnAsSettler();
	UFUNCTION(Server, Reliable) void ServerSell(FGuid SaleId, const TArray<FGuid>& ItemIds);

	UFUNCTION(Server, Reliable) void ServerClaimKit();
	UFUNCTION(Server, Reliable) void ServerLockerMove(FGuid ItemId, bool bStore);
	UFUNCTION(Server, Reliable) void ServerTravelTo(FName Destination);
	/** Action is an ELOSocialAction. */
	UFUNCTION(Server, Reliable) void ServerSocial(uint8 Action, const FString& Target, const FString& Extra);
	/** Action is an ELOPlotAction, applied to the plot the player last opened. */
	UFUNCTION(Server, Reliable) void ServerPlot(uint8 Action, FName Arg, FGuid ItemId, const FString& Target);
	UFUNCTION(Server, Reliable) void ServerVehicle(FName Kind, bool bBuy);
	UFUNCTION(Server, Reliable) void ServerTrunk(class ALOVehicle* Vehicle, FGuid ItemId, bool bStore);
	UFUNCTION(Server, Reliable) void ServerCollectDeliveries();
	UFUNCTION(Server, Reliable) void ServerFence(FGuid SaleId);
	UFUNCTION(Server, Reliable) void ServerSmuggle(FGuid SaleId);
	UFUNCTION(Server, Reliable) void ServerUseItem(FGuid ItemId);
	UFUNCTION(Server, Reliable) void ServerGoOnDuty(uint8 Rank);
	UFUNCTION(Server, Reliable) void ServerBuyTicket(uint8 Rank);
	/** Action is an ELOMoneyAction. Amount <= 0 means all of it. */
	UFUNCTION(Server, Reliable) void ServerMoney(uint8 Action, int64 Amount);
	/** Action is an ELOStashAction. Amount <= 0 means all of it, or as much as fits. */
	UFUNCTION(Server, Reliable) void ServerStash(uint8 Action, int64 Amount);
	/** One roulette spin with chips. Bet is an ELORouletteBet. */
	UFUNCTION(Server, Reliable) void ServerRoulette(uint8 Bet, int32 Pick, int64 Stake);
	/** One trade at the barter door (index into LOBarter::Deals). */
	UFUNCTION(Server, Reliable) void ServerBarter(int32 Deal);
	/** New FLOStyle::Pack() from the house wardrobe. Face and eyes are kept: only hair and clothes change there. */
	UFUNCTION(Server, Reliable) void ServerWardrobe(int32 Style);
	/** Claims an Operation Board reward (index into LOBoard::Steps). */
	UFUNCTION(Server, Reliable) void ServerClaimBoard(int32 Step);
	/** Wears an earned board mask (NAME_None for the plain one). */
	UFUNCTION(Server, Reliable) void ServerWearMask(FName Cosmetic);
	/** One blackjack move (an ELOBlackjackAction). Stake is read on Deal only. */
	UFUNCTION(Server, Reliable) void ServerBlackjack(uint8 Action, int64 Stake);
	/** Client only: the stake picked on the roulette page. */
	int64 RouletteStake = 1000;

	// Test hooks. Ignored unless the server runs with -LOTestHooks, and compiled out of Shipping.
	UFUNCTION(Server, Reliable) void ServerTestTeleport(FVector Location);
	UFUNCTION(Server, Reliable) void ServerTestKill();
	UFUNCTION(Server, Reliable) void ServerTestHurt();
	/** Test hook: make every profile save on this server fail (LO.FailSaves), or work again. */
	UFUNCTION(Server, Reliable) void ServerTestFailSaves(bool bFail);
	UFUNCTION(Server, Reliable) void ServerTestGive(FName ItemId, int32 Quantity, int32 Money);
	/** Tests: a vehicle of this kind, owned by this player, standing here. */
	UFUNCTION(Server, Reliable) void ServerTestVehicle(FName Kind, FVector Location, float Yaw);
	UFUNCTION(Server, Reliable) void ServerTestFeat(FName Feat, int32 By);
	/** Test hook: a cash pile from a sale by someone else, in front of this player. */
	UFUNCTION(Server, Reliable) void ServerTestCash(int64 Amount, const FString& Seller);

	void SetPage(ELOMenuPage Page);
	ELOMenuPage GetPage() const { return Page; }
	void ApplyInteractKey();
	/** Keys the interact action may not take over. */
	static bool IsReservedKey(const FKey& Key);

	/** Best interactable in reach of the local player. */
	TWeakObjectPtr<AActor> Candidate;
	TWeakObjectPtr<ALOVehicle> TrunkVehicle;
	TMap<FGuid, FLORaidAlert> Alerts;
	/** Local marker set by Rook. Cleared on arrival. */
	TWeakObjectPtr<AActor> GuideTarget;
	FText GuideLabel;
	void GuideTo(UClass* ActorClass, const FText& Label);
	TArray<TPair<double, FText>> Messages;

	// Last results, also read by the test driver.
	int32 LastSecured = 0;
	/** Latest notice while the Extracted page is open (it covers the HUD notices), e.g. while a fresh copy opens. */
	FText ReturnStatus;
	FGuid LastSaleId;
	bool bLastSaleOk = false;
	int64 LastPayout = 0;

private:
	void OnMove(const FInputActionValue& Value);
	void OnLook(const FInputActionValue& Value);
	void OnJump();
	void OnSprint();
	void OnSprintEnd();
	void OnFire();
	void OnInteract();
	void OnInteractEnd();
	void OnMask();
	void OnSurrender();
	void OnHeal();
	void OnCrew();
	void OnTrunk();
	void OnReload();
	void OnPrimary();
	void OnSidearm();
	void OnUnlocks();
	void OnCodex();
	void OnMap();
	void OnInventory();
	void OnSettings();
	void UpdateCandidate();
	void AddMessage(const FText& Message);

	UPROPERTY() TObjectPtr<UInputMappingContext> BaseContext;
	UPROPERTY() TObjectPtr<UInputMappingContext> InteractContext;
	UPROPERTY() TObjectPtr<UInputAction> InteractAction;

	FVector2D DriveInput = FVector2D::ZeroVector;
	double NextDrive = 0.0;
	TSharedPtr<SLOMenu> Menu;
	ELOMenuPage Page = ELOMenuPage::None;
};
