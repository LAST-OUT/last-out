// LAST OUT - a street store's page: its own stock and prices (DT_Shops); the pawn shop also buys clean goods.
#include "Game/LOShops.h"
#include "Player/LOPlayerController.h"
#include "Player/LOPlayerState.h"
#include "UI/LOStyle.h"
#include "UI/SLOMenu.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Layout/SWrapBox.h"
#include "Widgets/SBoxPanel.h"
#include "World/LOShopCounter.h"

#define LOCTEXT_NAMESPACE "LastOut"

const ALOShopCounter* SLOMenu::GetShopCounter() const
{
	const APawn* Pawn = Controller.IsValid() ? Controller->GetPawn() : nullptr;
	return Pawn ? ALOShopCounter::FindNear(Pawn->GetWorld(), Pawn->GetActorLocation(), NAME_None, 450.0) : nullptr;
}

void SLOMenu::BuildShop(TSharedRef<SVerticalBox> Root)
{
	const ALOPlayerState* PS = Controller->GetPlayerState<ALOPlayerState>();
	const ALOShopCounter* Counter = GetShopCounter();
	const FLOShopRow* Store = Counter ? LOShops::FindStore(Counter->ShopId) : nullptr;
	if (!Store)
	{
		Root->AddSlot().AutoHeight()[LOStyle::PageTitle(LOCTEXT("ShopGone", "Shop"), LOCTEXT("ShopGoneKick", "Walk back up to the counter."))];
		Root->AddSlot().AutoHeight().Padding(0, 12, 0, 0)[MakeButton(LOCTEXT("Leave", "Leave"), [this]() { Controller->SetPage(ELOMenuPage::None); })];
		return;
	}
	const FName ShopId = Counter->ShopId;
	if (ShopId != ShopShown)
	{
		ShopShown = ShopId;
		ShopPick = NAME_None;
		ShopSellPick.Invalidate();
		bShopSelling = bOpenShopOnSell && Store->BuyRate > 0.f;
		bOpenShopOnSell = false;
	}
	const bool bBuys = Store->BuyRate > 0.f;
	TSharedRef<SHorizontalBox> Head = SNew(SHorizontalBox);
	Root->AddSlot().AutoHeight().Padding(0, 0, 0, 14)[Head];
	Head->AddSlot().AutoWidth().VAlign(VAlign_Bottom).Padding(0, 0, 30, 0)[LOStyle::PageTitle(Store->DisplayName, Store->Kicker)];
	if (bBuys)
	{
		Head->AddSlot().AutoWidth().VAlign(VAlign_Bottom).Padding(0, 0, 6, 4)[LOStyle::SlantButton(LOCTEXT("ShopBuyTab", "Buy"), [this]() { bShopSelling = false; Rebuild(); }, !bShopSelling, 17, Store->IconName)];
		Head->AddSlot().AutoWidth().VAlign(VAlign_Bottom).Padding(0, 0, 6, 4)[LOStyle::SlantButton(LOCTEXT("ShopSellTab", "Sell"), [this]() { bShopSelling = true; Rebuild(); }, bShopSelling, 17, "Cash")];
	}
	Head->AddSlot().FillWidth(1.f).HAlign(HAlign_Right).VAlign(VAlign_Bottom).Padding(0, 0, 0, 4)[LOStyle::Chip("Cash", FText::Format(LOCTEXT("ShopMoney", "${0}"), FText::AsNumber(PS->Currency)), LOStyle::Money)];

	TSharedRef<SWrapBox> Cards = SNew(SWrapBox).UseAllottedSize(true).InnerSlotPadding(FVector2D(8, 8));
	TSharedRef<SVerticalBox> Info = SNew(SVerticalBox);
	Root->AddSlot().AutoHeight()
	[
		SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth()[SNew(SBox).WidthOverride(760.f).HeightOverride(540.f)[SNew(SScrollBox) + SScrollBox::Slot()[Cards]]]
		+ SHorizontalBox::Slot().AutoWidth().Padding(20, 0, 0, 0)[SNew(SBox).WidthOverride(300.f)[LOStyle::Card(Info, FLinearColor(-1, -1, -1), 16.f)]]
	];
	auto Picture = [&Info](FName ItemId, int32 Tier)
	{
		Info->AddSlot().AutoHeight().HAlign(HAlign_Center).Padding(0, 0, 0, 10)[LOStyle::ItemTile(ItemId, FText::GetEmpty(), FText::GetEmpty(), LOStyle::Rarity(Tier), 140.f, nullptr)];
	};

	if (bShopSelling)
	{
		// The pawn shop: everything carried that it will take, with its offer on the card.
		int32 Count = 0;
		for (const FLOItemInstance& Item : PS->Inventory.Items)
		{
			const FLOItemRow* Row = ULOGameSettings::FindItem(Item.ItemId);
			const int64 Offer = LOShops::GetOffer(ShopId, Item);
			if (!Row || Offer <= 0)
			{
				continue;
			}
			++Count;
			const FGuid Id = Item.InstanceId;
			Cards->AddSlot()[LOStyle::ItemTile(Item.ItemId, Row->DisplayName, FText::Format(LOCTEXT("ShopOffer", "${0}"), FText::AsNumber(Offer)), LOStyle::Rarity(Row->Tier), 92.f,
				[this, Id]() { ShopSellPick = Id; Rebuild(); }, ShopSellPick == Id)];
		}
		const FLOItemInstance* Pick = ShopSellPick.IsValid() ? PS->Inventory.Find(ShopSellPick) : nullptr;
		const FLOItemRow* Row = Pick ? ULOGameSettings::FindItem(Pick->ItemId) : nullptr;
		const int64 Offer = Pick ? LOShops::GetOffer(ShopId, *Pick) : 0;
		if (Row && Offer > 0)
		{
			const FGuid Id = ShopSellPick;
			Picture(Pick->ItemId, Row->Tier);
			Info->AddSlot().AutoHeight()[LOStyle::HeadingText(Row->DisplayName, 22, LOStyle::Text)];
			Info->AddSlot().AutoHeight().Padding(0, 6, 0, 10)[LOStyle::Label(FText::Format(LOCTEXT("ShopWorth", "Worth ${0} at the market. The counter pays {1}%."), FText::AsNumber(ULOGameSettings::GetItemValue(*Pick)), FMath::RoundToInt(Store->BuyRate * 100.f)), 11, LOStyle::Dim)];
			Info->AddSlot().AutoHeight().Padding(0, 0, 0, 10)[LOStyle::HeadingText(FText::Format(LOCTEXT("ShopPays", "Pays ${0}"), FText::AsNumber(Offer)), 20, LOStyle::Money)];
			Info->AddSlot().AutoHeight()[LOStyle::BigButton(LOCTEXT("ShopSell", "Sell"), [this, Id, ShopId]() { Controller->ServerShop(FGuid::NewGuid(), ShopId, NAME_None, Id); ShopSellPick.Invalidate(); })];
		}
		else
		{
			Info->AddSlot().AutoHeight()[LOStyle::HeadingText(Count > 0 ? LOCTEXT("ShopPickSell", "Pick something to sell") : LOCTEXT("ShopNothing", "Nothing they want"), 22, LOStyle::Dim)];
			Info->AddSlot().AutoHeight().Padding(0, 6)[LOStyle::Label(LOCTEXT("ShopSellHelp", "Clean goods only. Hot goods go to the Fence; issued and starter gear can't be sold."), 11, LOStyle::Dim)];
		}
	}
	else
	{
		for (const FLOShopRow* Line : LOShops::GetStock(ShopId))
		{
			const FLOItemRow* Row = ULOGameSettings::FindItem(Line->ItemId);
			if (!Row)
			{
				continue;
			}
			const int32 Left = Counter->GetLeft(Line->ItemId);
			const bool bLicensed = Line->Unlock.IsNone() || PS->Unlocks.Contains(Line->Unlock);
			const bool bOpen = bLicensed && Left != 0;
			const FName ItemId = Line->ItemId;
			const FText Corner = Line->Quantity > 1 ? FText::Format(LOCTEXT("ShopQty", "x{0}"), Line->Quantity) : FText::GetEmpty();
			Cards->AddSlot()
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight()[SNew(SBox).RenderOpacity(bOpen ? 1.f : 0.4f)[LOStyle::ItemTile(ItemId, Row->DisplayName, Corner, LOStyle::Rarity(Row->Tier), 92.f, [this, ItemId]() { ShopPick = ItemId; Rebuild(); }, ShopPick == ItemId)]]
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 2, 0, 0)[LOStyle::Label(FText::Format(LOCTEXT("ShopTilePrice", "${0}"), FText::AsNumber(Line->Price)), 12, Line->Price <= PS->Currency ? LOStyle::Money : LOStyle::Danger)]
			];
		}
		const FLOShopRow* Line = ShopPick.IsNone() ? nullptr : LOShops::FindLine(ShopId, ShopPick);
		const FLOItemRow* Row = Line ? ULOGameSettings::FindItem(Line->ItemId) : nullptr;
		if (Line && Row)
		{
			const FName ItemId = ShopPick;
			const int32 Left = Counter->GetLeft(ItemId);
			const bool bLicensed = Line->Unlock.IsNone() || PS->Unlocks.Contains(Line->Unlock);
			Picture(ItemId, Row->Tier);
			Info->AddSlot().AutoHeight()[LOStyle::HeadingText(Line->Quantity > 1 ? FText::Format(LOCTEXT("ShopLineQty", "{0} x{1}"), Row->DisplayName, Line->Quantity) : Row->DisplayName, 22, LOStyle::Text)];
			Info->AddSlot().AutoHeight().Padding(0, 6, 0, 10)[LOStyle::Label(FText::Format(LOCTEXT("ShopLineInfo", "Takes {0} x {1} in the bag.  {2}"), Row->GridSize.X, Row->GridSize.Y,
				Left < 0 ? LOCTEXT("ShopAlways", "Always in stock.") : Left == 0 ? LOCTEXT("ShopSoldOut", "Sold out until the restock.") : FText::Format(LOCTEXT("ShopLeft", "{0} left on the shelf."), Left)), 11, Left == 0 ? LOStyle::Danger : LOStyle::Dim)];
			if (!bLicensed)
			{
				Info->AddSlot().AutoHeight().Padding(0, 0, 0, 10)[LOStyle::Label(LOCTEXT("ShopLicence", "Licensed line: unlock it in LOGISTICS first."), 11, LOStyle::Danger)];
			}
			Info->AddSlot().AutoHeight().Padding(0, 0, 0, 10)[LOStyle::HeadingText(FText::Format(LOCTEXT("ShopPrice", "Price ${0}"), FText::AsNumber(Line->Price)), 20, Line->Price <= PS->Currency ? LOStyle::Money : LOStyle::Danger)];
			if (bLicensed && Left != 0)
			{
				Info->AddSlot().AutoHeight()[LOStyle::BigButton(LOCTEXT("ShopBuy", "Buy"), [this, ItemId, ShopId]() { Controller->ServerShop(FGuid::NewGuid(), ShopId, ItemId, FGuid()); })];
			}
		}
		else
		{
			Info->AddSlot().AutoHeight()[LOStyle::HeadingText(LOCTEXT("ShopPick", "Pick an item"), 22, LOStyle::Dim)];
			Info->AddSlot().AutoHeight().Padding(0, 6)[LOStyle::Label(LOCTEXT("ShopHelp", "Shelves restock every quarter hour. Rarer kit comes from raids, the Black Market and LOGISTICS."), 11, LOStyle::Dim)];
		}
	}
	Root->AddSlot().AutoHeight().Padding(0, 12, 0, 0)[MakeButton(LOCTEXT("Leave", "Leave"), [this]() { Controller->SetPage(ELOMenuPage::None); })];
}

#undef LOCTEXT_NAMESPACE
