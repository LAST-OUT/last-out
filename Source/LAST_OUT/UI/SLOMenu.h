// LAST OUT - inventory grid, protected market, settings and extraction screens.
#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"
#include "Core/LOTypes.h"

class ALOPlayerController;
class ALOShopCounter;
class SVerticalBox;

/** Flat button that takes its colour from ButtonColorAndOpacity. */
const struct FButtonStyle& GetMenuButtonStyle();
TSharedRef<SWidget> MakeMenuText(const FText& Text, int32 Size = 14, FLinearColor Color = FLinearColor::White);

class SLOMenu : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SLOMenu) {}
		SLATE_ARGUMENT(TWeakObjectPtr<ALOPlayerController>, Controller)
	SLATE_END_ARGS()

	void Construct(const FArguments& Args);
	virtual bool SupportsKeyboardFocus() const override { return true; }
	virtual FReply OnKeyDown(const FGeometry& Geometry, const FKeyEvent& Event) override;

	void Rebuild();
	/** Rebuilds only when replicated data changed, so clicks are never lost to a refresh. */
	void RefreshIfChanged();
	void OnSaleResult(const FGuid& SaleId);
	/** Preview shots (-LOHudPages=ShopSell): the next store page opens on its Sell tab. */
	static inline bool bOpenShopOnSell = false;

private:
	FString MakeSignature() const;
	void BuildTabs(TSharedRef<SVerticalBox> Root);
	void BuildInventory(TSharedRef<SVerticalBox> Root);
	void BuildUnlocks(TSharedRef<SVerticalBox> Root);
	void BuildOutfitter(TSharedRef<SVerticalBox> Root);
	void BuildMarket(TSharedRef<SVerticalBox> Root);
	void BuildSettings(TSharedRef<SVerticalBox> Root);
	void BuildExtracted(TSharedRef<SVerticalBox> Root);
	void BuildShiftOver(TSharedRef<SVerticalBox> Root);
	void BuildDuty(TSharedRef<SVerticalBox> Root);
	void BuildFence(TSharedRef<SVerticalBox> Root);
	void BuildSmuggler(TSharedRef<SVerticalBox> Root);
	void BuildStash(TSharedRef<SVerticalBox> Root);
	void BuildCrew(TSharedRef<SVerticalBox> Root);
	void BuildPlot(TSharedRef<SVerticalBox> Root);
	void BuildStorage(TSharedRef<SVerticalBox> Root);
	void BuildWorkshop(TSharedRef<SVerticalBox> Root);
	void BuildVehicles(TSharedRef<SVerticalBox> Root);
	void BuildTrunk(TSharedRef<SVerticalBox> Root);
	/** A raided loot spot or a dropped bag: its grid next to the player's, click to move, Take all. */
	void BuildLoot(TSharedRef<SVerticalBox> Root);
	/** The loot container shown and when it opened: an empty grid reads "Searching..." until its contents replicate. */
	TWeakObjectPtr<AActor> LootShown;
	double LootOpenedAt = 0.0;
	bool IsLootSearching(const AActor* Source, const FLOInventoryData& Contents) const;
	/** A street store's counter (UI/SLOMenuShop.cpp): its stock, or (pawn shop) what it buys from the bag. */
	void BuildShop(TSharedRef<SVerticalBox> Root);
	const ALOShopCounter* GetShopCounter() const;
	FName ShopShown;
	FName ShopPick;
	FGuid ShopSellPick;
	bool bShopSelling = false;
	/** Space on the map flips between the whole map and a close view of you. */
	bool bMapOnMe = false;
	/** Two grids side by side. Move gets the item and whether it goes from carried into the other grid. */
	void BuildTransfer(TSharedRef<SVerticalBox> Root, const FText& Title, const FText& Help, const FLOInventoryData& Other, TFunction<void(const FGuid&, bool)> Move);
	TSharedRef<SWidget> MakeWorldMap(bool bShowHere);
	void BuildRook(TSharedRef<SVerticalBox> Root);
	void BuildLocker(TSharedRef<SVerticalBox> Root);
	void BuildTravel(TSharedRef<SVerticalBox> Root);
	void BuildKeyBox(TSharedRef<SVerticalBox> Root, const class ALOPlot* Plot);
	void BuildHousePlan(TSharedRef<SVerticalBox> Root);
	void BuildSecurity(TSharedRef<SVerticalBox> Root, const class ALOPlot* Plot);
	void BuildCodex(TSharedRef<SVerticalBox> Root);
	/** Laundering desk, bank counter or ATM, by Controller->MoneyPlace (SLOMenuMoney.cpp). */
	void BuildMoney(TSharedRef<SVerticalBox> Root);
	void BuildCasino(TSharedRef<SVerticalBox> Root);
	void BuildBarter(TSharedRef<SVerticalBox> Root);
	void BuildWardrobe(TSharedRef<SVerticalBox> Root);
	void BuildBoard(TSharedRef<SVerticalBox> Root);
	void BuildBlackjack(TSharedRef<SVerticalBox> Root);
	/** With OnItem set, clicking an item calls it instead of selecting the item for moving. */
	TSharedRef<SWidget> MakeGrid(const FLOInventoryData& Inventory, TFunction<void(const FGuid&)> OnItem = nullptr);
	TSharedRef<SWidget> MakeButton(const FText& Label, TFunction<void()> Action);
	void ClickCell(FIntPoint Cell);

	TWeakObjectPtr<ALOPlayerController> Controller;
	FName Branch;
	FName SelectedUnlock;
	/** Black Market tab: Gear, Vehicles, Construction. */
	FName MarketTab = TEXT("Gear");
	FName MarketPick;
	bool bCodexTips = false;
	int32 CodexPick = 0;
	/** Duty officer: which line they say when spoken to, -1 before the first. */
	int32 OfficerLine = -1;
	FGuid Selected;
	bool bSelectedRotated = false;
	bool bCapturingKey = false;
	/** Graphics, Display or Camera on the settings page. */
	int32 SettingsTab = 0;
	bool bConfirmSell = false;
	/** Kept until the server answers, so pressing Sell again retries the same sale. */
	FGuid PendingSale;
	TArray<FGuid> PendingItems;
	FString Signature;
};
