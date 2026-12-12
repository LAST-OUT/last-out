// LAST OUT - the barter door page (North Plaza, safe area): goods plus cash in, heist tools out.
#include "Player/LOPlayerController.h"
#include "Player/LOPlayerState.h"
#include "Profile/LOProfile.h"
#include "UI/LOStyle.h"
#include "UI/SLOMenu.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"

#define LOCTEXT_NAMESPACE "LastOut"

namespace
{
	FText ItemName(FName Id)
	{
		const FLOItemRow* Row = ULOGameSettings::FindItem(Id);
		return Row ? Row->DisplayName : FText::FromName(Id);
	}

	FLinearColor ItemColor(FName Id)
	{
		const FLOItemRow* Row = ULOGameSettings::FindItem(Id);
		return LOStyle::Rarity(Row ? FMath::Max(Row->Tier, 2) : 2);
	}
}

void SLOMenu::BuildBarter(TSharedRef<SVerticalBox> Root)
{
	const ALOPlayerState* PS = Controller->GetPlayerState<ALOPlayerState>();
	Root->AddSlot().AutoHeight().Padding(0, 0, 0, 8)[LOStyle::PageTitle(LOCTEXT("BtTitle", "The door"), LOCTEXT("BtKicker", "NO NAMES. GOODS AND CASH THROUGH THE SLOT."))];
	Root->AddSlot().AutoHeight().Padding(0, 0, 0, 12)[LOStyle::Chip("Cash", FText::Format(LOCTEXT("BtCash", "${0}"), FText::AsNumber(PS->Currency)), LOStyle::Money)];

	const TArray<FLOBarterDeal>& Deals = LOBarter::Deals();
	for (int32 Index = 0; Index < Deals.Num(); ++Index)
	{
		const FLOBarterDeal& Deal = Deals[Index];
		FString Ignored;
		FLOProfile Wallet;
		Wallet.Currency = PS->Currency;
		const bool bCan = LOBarter::CanMake(Wallet, PS->Inventory, Index, Ignored);

		TSharedRef<SHorizontalBox> Row = SNew(SHorizontalBox);
		for (const TPair<FName, int32>& Input : Deal.Inputs)
		{
			const int32 Have = PS->Inventory.Count(Input.Key);
			Row->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, 8, 0)
				[LOStyle::ItemTile(Input.Key, ItemName(Input.Key), FText::Format(LOCTEXT("BtHave", "{0}/{1}"), FMath::Min(Have, Input.Value), Input.Value), Have >= Input.Value ? LOStyle::Rarity(1) : FLinearColor(0.22f, 0.22f, 0.2f), 64.f, nullptr)];
		}
		Row->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(4, 0, 12, 0)
			[LOStyle::HeadingText(FText::Format(LOCTEXT("BtPlusCash", "+ ${0}"), FText::AsNumber(Deal.Cash)), 16, PS->Currency >= Deal.Cash ? LOStyle::Money : LOStyle::Danger)];
		Row->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, 12, 0)[LOStyle::HeadingText(FText::FromString(TEXT(">>")), 22, LOStyle::Sand)];
		Row->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, 16, 0)[LOStyle::ItemTile(Deal.Result, ItemName(Deal.Result), FText::GetEmpty(), ItemColor(Deal.Result), 64.f, nullptr)];
		Row->AddSlot().FillWidth(1.f).VAlign(VAlign_Center)[LOStyle::HeadingText(ItemName(Deal.Result), 18, LOStyle::Text)];
		Row->AddSlot().AutoWidth().VAlign(VAlign_Center)
			[LOStyle::SlantButton(LOCTEXT("BtMake", "Make deal"), [this, Index]() { Controller->ServerBarter(Index); }, bCan, 15)];
		Root->AddSlot().AutoHeight().Padding(0, 0, 0, 6)[SNew(SBox).WidthOverride(760.f)[LOStyle::Card(Row, FLinearColor(-1, -1, -1), 8.f)]];
	}
	Root->AddSlot().AutoHeight().Padding(0, 6, 0, 0)[LOStyle::Label(LOCTEXT("BtHelp", "Parts come from jobs: wire and parts from the yards, signal modules from offices and the Spire, fuses from the vaults. A lit button means you carry everything."), 11, LOStyle::Dim)];
	Root->AddSlot().AutoHeight().Padding(0, 12, 0, 0)[MakeButton(LOCTEXT("BtLeave", "Walk away"), [this]() { Controller->SetPage(ELOMenuPage::None); })];
}

#undef LOCTEXT_NAMESPACE
