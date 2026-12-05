// LAST OUT - the money page: laundering desk (house), bank counter and ATMs (Black Perch, Ashford Reach).
#include "GameFramework/GameStateBase.h"
#include "Player/LOPlayerController.h"
#include "Player/LOPlayerState.h"
#include "Profile/LOProfile.h"
#include "UI/LOStyle.h"
#include "UI/SLOMenu.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "World/LOBase.h"

#define LOCTEXT_NAMESPACE "LastOut"

static FText MoneyDollars(int64 Amount) { return FText::Format(LOCTEXT("Dollars", "${0}"), FText::AsNumber(Amount)); }

static FText Duration(int64 Seconds)
{
	return Seconds >= 3600 ? FText::Format(LOCTEXT("DurH", "{0} h {1} min"), Seconds / 3600, (Seconds % 3600) / 60)
		: FText::Format(LOCTEXT("DurM", "{0} min {1} s"), Seconds / 60, Seconds % 60);
}

void SLOMenu::BuildMoney(TSharedRef<SVerticalBox> Root)
{
	const ALOPlayerState* PS = Controller->GetPlayerState<ALOPlayerState>();
	const ELOMoneyPlace Place = Controller->MoneyPlace;
	if (Place == ELOMoneyPlace::Casino)
	{
		BuildCasino(Root);
		return;
	}
	auto Act = [this](ELOMoneyAction Action, int64 Amount) { Controller->ServerMoney(uint8(Action), Amount); };

	// Desk numbers keep moving between server updates: count forward from when the server last counted.
	FLOProfile Desk;
	Desk.WashDirty = PS->WashDirty;
	Desk.WashClean = PS->WashClean;
	Desk.WashLevel = PS->WashLevel;
	const AGameStateBase* GameState = Controller->GetWorld()->GetGameState();
	const double Since = GameState ? FMath::Max(0.0, GameState->GetServerWorldTimeSeconds() - PS->WashCountedAt) : 0.0;
	Desk.WashUpdated = FDateTime::UtcNow() - FTimespan::FromSeconds(Since);
	LOMoney::Advance(Desk, FDateTime::UtcNow());

	const FText Title = Place == ELOMoneyPlace::Desk ? LOCTEXT("MnDesk", "Laundering desk") : Place == ELOMoneyPlace::Bank ? LOCTEXT("MnBank", "Bank counter") : LOCTEXT("MnAtm", "ATM");
	const FText Kicker = Place == ELOMoneyPlace::Desk ? LOCTEXT("MnDeskK", "DIRTY CASH IN, CLEAN MONEY OUT") : LOCTEXT("MnBankK", "CLEAN MONEY ONLY");
	Root->AddSlot().AutoHeight().Padding(0, 0, 0, 10)[LOStyle::PageTitle(Title, Kicker)];

	// Wallet row: cash at risk, bank safe.
	TSharedRef<SHorizontalBox> Wallet = SNew(SHorizontalBox);
	Wallet->AddSlot().AutoWidth().Padding(0, 0, 10, 0)[LOStyle::Chip("Cash", MoneyDollars(PS->Currency), LOStyle::Money)];
	Wallet->AddSlot().AutoWidth()[LOStyle::Chip("Bank", PS->bBankAccount ? MoneyDollars(PS->Bank) : LOCTEXT("MnNoAcct", "No account"), PS->bBankAccount ? LOStyle::Text : LOStyle::Dim)];
	Root->AddSlot().AutoHeight().Padding(0, 0, 0, 6)[Wallet];
	Root->AddSlot().AutoHeight().Padding(0, 0, 0, 14)[LOStyle::Label(LOCTEXT("MnRisk", "Cash in hand is at risk: an arrested criminal loses a quarter of it. Money in the bank is safe."), 11, LOStyle::Dim)];

	if (Place == ELOMoneyPlace::Desk)
	{
		const int64 Rate = LOMoney::RatePerHour(PS->ViewedPlot ? PS->ViewedPlot->LaunderLevel : Desk.WashLevel);
		const int64 Left = LOMoney::SecondsLeft(Desk);
		TSharedRef<SVerticalBox> Info = SNew(SVerticalBox);
		Info->AddSlot().AutoHeight()[LOStyle::HeadingText(FText::Format(LOCTEXT("MnMachines", "Counting machines: level {0}"), PS->ViewedPlot ? PS->ViewedPlot->LaunderLevel : 0), 18, LOStyle::Text)];
		Info->AddSlot().AutoHeight().Padding(0, 2, 0, 10)[LOStyle::Label(FText::Format(LOCTEXT("MnRate", "{0} an hour. More machines at the property post."), MoneyDollars(Rate)), 11, LOStyle::Dim)];
		Info->AddSlot().AutoHeight()[LOStyle::HeadingText(FText::Format(LOCTEXT("MnDirty", "In the machines: {0}"), MoneyDollars(Desk.WashDirty)), 20, LOStyle::Sand)];
		Info->AddSlot().AutoHeight().Padding(0, 2, 0, 6)[LOStyle::Label(Left > 0 ? FText::Format(LOCTEXT("MnLeft", "Done in {0}"), Duration(Left)) : LOCTEXT("MnIdle", "Idle"), 11, LOStyle::Dim)];
		Info->AddSlot().AutoHeight()[LOStyle::HeadingText(FText::Format(LOCTEXT("MnClean", "Clean, ready to transfer: {0}"), MoneyDollars(Desk.WashClean)), 20, LOStyle::Money)];
		Root->AddSlot().AutoHeight().Padding(0, 0, 0, 12)[LOStyle::Card(Info)];

		TSharedRef<SHorizontalBox> Buttons = SNew(SHorizontalBox);
		Buttons->AddSlot().AutoWidth().Padding(0, 0, 8, 0)[MakeButton(LOCTEXT("MnLoadAll", "Load all cash"), [Act]() { Act(ELOMoneyAction::Load, 0); })];
		Buttons->AddSlot().AutoWidth().Padding(0, 0, 8, 0)[MakeButton(LOCTEXT("MnLoad1k", "Load $1,000"), [Act]() { Act(ELOMoneyAction::Load, 1000); })];
		Buttons->AddSlot().AutoWidth()[LOStyle::BigButton(LOCTEXT("MnTransfer", "Transfer to bank"), [Act]() { Act(ELOMoneyAction::Transfer, 0); })];
		Root->AddSlot().AutoHeight()[Buttons];
		if (!PS->bBankAccount)
		{
			Root->AddSlot().AutoHeight().Padding(0, 8, 0, 0)[LOStyle::Label(LOCTEXT("MnNeedAcct", "Transfers need a bank account: open one at the bank counter in Ashford Reach."), 11, LOStyle::Danger)];
		}
	}
	else
	{
		if (Place == ELOMoneyPlace::Bank && !PS->bBankAccount)
		{
			Root->AddSlot().AutoHeight().Padding(0, 0, 0, 8)[LOStyle::Label(FText::Format(LOCTEXT("MnOpenHelp", "An account costs {0}. The bank does not serve anyone masked or wanted."), MoneyDollars(LOMoney::AccountPrice)), 13, LOStyle::Text)];
			Root->AddSlot().AutoHeight().Padding(0, 0, 0, 12)[LOStyle::BigButton(LOCTEXT("MnOpen", "Open an account"), [Act]() { Act(ELOMoneyAction::OpenAccount, 0); })];
		}
		if (PS->bBankAccount)
		{
			TSharedRef<SHorizontalBox> Buttons = SNew(SHorizontalBox);
			for (const int64 Amount : { int64(500), int64(1000), int64(5000) })
			{
				Buttons->AddSlot().AutoWidth().Padding(0, 0, 8, 0)[MakeButton(FText::Format(LOCTEXT("MnTake", "Withdraw {0}"), MoneyDollars(Amount)), [Act, Amount]() { Act(ELOMoneyAction::Withdraw, Amount); })];
			}
			Buttons->AddSlot().AutoWidth()[LOStyle::BigButton(LOCTEXT("MnTakeAll", "Withdraw all"), [Act]() { Act(ELOMoneyAction::Withdraw, 0); })];
			Root->AddSlot().AutoHeight()[Buttons];
		}
		else if (Place == ELOMoneyPlace::Atm)
		{
			Root->AddSlot().AutoHeight()[LOStyle::Label(LOCTEXT("MnAtmNo", "No account. Open one at the bank counter in Ashford Reach."), 13, LOStyle::Danger)];
		}
	}
	Root->AddSlot().AutoHeight().Padding(0, 14, 0, 0)[MakeButton(LOCTEXT("MnLeave", "Leave"), [this]() { Controller->SetPage(ELOMenuPage::None); })];
}

#undef LOCTEXT_NAMESPACE
