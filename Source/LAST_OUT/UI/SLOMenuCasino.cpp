// LAST OUT - the roulette page (North Plaza, safe area): exchange cash for chips, pick a stake, place a bet.
#include "Player/LOPlayerController.h"
#include "Player/LOPlayerState.h"
#include "Profile/LOProfile.h"
#include "UI/LOStyle.h"
#include "UI/SLOMenu.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "LastOut"

namespace
{
	const FLinearColor FeltRed(0.55f, 0.06f, 0.05f);
	const FLinearColor FeltBlack(0.05f, 0.05f, 0.05f);
	const FLinearColor FeltGreen(0.04f, 0.3f, 0.12f);

	FText Dollars(int64 Amount) { return FText::Format(LOCTEXT("CsDollars", "${0}"), FText::AsNumber(Amount)); }

	FLinearColor PocketColor(int32 Pocket) { return Pocket == 0 ? FeltGreen : LOCasino::IsRed(Pocket) ? FeltRed : FeltBlack; }

	/** One square on the table: a coloured cell with a label, outlined when it is the last pocket. */
	TSharedRef<SWidget> Cell(const FText& Label, FLinearColor Fill, float Width, float Height, bool bLast, TFunction<void()> Action)
	{
		return SNew(SBox).WidthOverride(Width).HeightOverride(Height).Padding(1.5f)
			[
				SNew(SButton).IsFocusable(false).ButtonStyle(&LOStyle::ButtonStyle()).ContentPadding(0.f).ButtonColorAndOpacity(Fill)
				.OnClicked_Lambda([Action = MoveTemp(Action)]() { Action(); return FReply::Handled(); })
				[
					SNew(SOverlay)
					+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)[SNew(STextBlock).Text(Label).Font(LOStyle::Heading(15)).ColorAndOpacity(LOStyle::Text)]
					+ SOverlay::Slot()[SNew(SImage).Visibility(bLast ? EVisibility::HitTestInvisible : EVisibility::Collapsed).Image(LOStyle::Brush("Brackets")).ColorAndOpacity(LOStyle::Accent)]
				]
			];
	}
}

void SLOMenu::BuildCasino(TSharedRef<SVerticalBox> Root)
{
	const ALOPlayerState* PS = Controller->GetPlayerState<ALOPlayerState>();
	const int64 Stake = Controller->RouletteStake;
	auto Exchange = [this](ELOMoneyAction Action, int64 Amount) { Controller->ServerMoney(uint8(Action), Amount); };
	auto Bet = [this, Stake](ELORouletteBet What, int32 Pick) { Controller->ServerRoulette(uint8(What), Pick, Stake); };

	Root->AddSlot().AutoHeight().Padding(0, 0, 0, 10)[LOStyle::PageTitle(LOCTEXT("CsTitle", "Roulette"), LOCTEXT("CsKicker", "ONE GREEN ZERO. THE HOUSE ALWAYS HAS AN EDGE."))];

	// Wallet and the last spin.
	TSharedRef<SHorizontalBox> Top = SNew(SHorizontalBox);
	Top->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, 10, 0)[LOStyle::Chip("Cash", Dollars(PS->Currency), LOStyle::Money)];
	Top->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, 24, 0)[LOStyle::Chip("Chip", FText::Format(LOCTEXT("CsChips", "{0} in chips"), Dollars(PS->Chips)), LOStyle::Accent)];
	if (PS->LastPocket >= 0)
	{
		Top->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, 10, 0)
			[SNew(SBox).WidthOverride(54.f).HeightOverride(54.f)[LOStyle::Card(SNew(SBox).HAlign(HAlign_Center).VAlign(VAlign_Center)[LOStyle::HeadingText(FText::AsNumber(PS->LastPocket), 26, LOStyle::Text)], PocketColor(PS->LastPocket), 0.f)]];
		Top->AddSlot().AutoWidth().VAlign(VAlign_Center)[LOStyle::Label(PS->LastReturned > 0 ? FText::Format(LOCTEXT("CsWon", "Last spin paid {0}"), Dollars(PS->LastReturned)) : LOCTEXT("CsLost", "Last spin lost"), 13, PS->LastReturned > 0 ? LOStyle::Money : LOStyle::Dim)];
	}
	Root->AddSlot().AutoHeight().Padding(0, 0, 0, 12)[Top];

	// Exchange: cash to chips and back. Chips are seized like cash, so they are no place to hide money.
	TSharedRef<SHorizontalBox> Swap = SNew(SHorizontalBox);
	Swap->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, 12, 0)[LOStyle::HeadingText(LOCTEXT("CsExchange", "EXCHANGE"), 15, LOStyle::Sand)];
	for (const int64 Amount : { int64(1000), int64(10000) })
	{
		Swap->AddSlot().AutoWidth().Padding(0, 0, 8, 0)[MakeButton(FText::Format(LOCTEXT("CsBuy", "Buy {0}"), Dollars(Amount)), [Exchange, Amount]() { Exchange(ELOMoneyAction::BuyChips, Amount); })];
	}
	Swap->AddSlot().AutoWidth().Padding(0, 0, 8, 0)[MakeButton(LOCTEXT("CsBuyAll", "All cash to chips"), [Exchange]() { Exchange(ELOMoneyAction::BuyChips, 0); })];
	Swap->AddSlot().AutoWidth()[MakeButton(LOCTEXT("CsCash", "Cash out all chips"), [Exchange]() { Exchange(ELOMoneyAction::CashChips, 0); })];
	Root->AddSlot().AutoHeight().Padding(0, 0, 0, 12)[Swap];

	// Stake.
	TSharedRef<SHorizontalBox> Stakes = SNew(SHorizontalBox);
	Stakes->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, 12, 0)[LOStyle::HeadingText(LOCTEXT("CsStake", "STAKE"), 15, LOStyle::Sand)];
	for (const int64 Amount : { int64(100), int64(1000), int64(5000), int64(25000), LOCasino::MaxStake })
	{
		Stakes->AddSlot().AutoWidth().Padding(0, 0, 6, 0)[LOStyle::SlantButton(Dollars(Amount), [this, Amount]() { Controller->RouletteStake = Amount; }, Stake == Amount, 15)];
	}
	Root->AddSlot().AutoHeight().Padding(0, 0, 0, 12)[Stakes];

	// The table: zero on the left, three rows of twelve, then the outside bets. Click a square to bet the stake on it.
	const float W = 46.f;
	const float H = 40.f;
	const int32 Last = PS->LastPocket;
	TSharedRef<SVerticalBox> Rows = SNew(SVerticalBox);
	for (int32 Row = 0; Row < 3; ++Row)
	{
		TSharedRef<SHorizontalBox> Line = SNew(SHorizontalBox);
		for (int32 Column = 0; Column < 12; ++Column)
		{
			const int32 Number = Column * 3 + 3 - Row;
			Line->AddSlot().AutoWidth()[Cell(FText::AsNumber(Number), PocketColor(Number), W, H, Number == Last, [Bet, Number]() { Bet(ELORouletteBet::Number, Number); })];
		}
		Rows->AddSlot().AutoHeight()[Line];
	}
	TSharedRef<SHorizontalBox> Dozens = SNew(SHorizontalBox);
	for (int32 Dozen = 0; Dozen < 3; ++Dozen)
	{
		Dozens->AddSlot().AutoWidth()[Cell(FText::Format(LOCTEXT("CsDozen", "{0} to {1}"), Dozen * 12 + 1, Dozen * 12 + 12), FeltGreen, W * 4, H, false, [Bet, Dozen]() { Bet(ELORouletteBet::Dozen, Dozen); })];
	}
	Rows->AddSlot().AutoHeight()[Dozens];
	TSharedRef<SHorizontalBox> Outside = SNew(SHorizontalBox);
	const TPair<ELORouletteBet, FText> Evens[] = {
		{ ELORouletteBet::Low, LOCTEXT("CsLow", "1 to 18") }, { ELORouletteBet::Even, LOCTEXT("CsEven", "Even") },
		{ ELORouletteBet::Red, LOCTEXT("CsRed", "Red") }, { ELORouletteBet::Black, LOCTEXT("CsBlack", "Black") },
		{ ELORouletteBet::Odd, LOCTEXT("CsOdd", "Odd") }, { ELORouletteBet::High, LOCTEXT("CsHigh", "19 to 36") } };
	for (const TPair<ELORouletteBet, FText>& Even : Evens)
	{
		const ELORouletteBet What = Even.Key;
		const FLinearColor Fill = What == ELORouletteBet::Red ? FeltRed : What == ELORouletteBet::Black ? FeltBlack : FeltGreen;
		Outside->AddSlot().AutoWidth()[Cell(Even.Value, Fill, W * 2, H, false, [Bet, What]() { Bet(What, 0); })];
	}
	Rows->AddSlot().AutoHeight()[Outside];

	TSharedRef<SHorizontalBox> Table = SNew(SHorizontalBox);
	Table->AddSlot().AutoWidth()[Cell(FText::AsNumber(0), FeltGreen, W, H * 3, Last == 0, [Bet]() { Bet(ELORouletteBet::Number, 0); })];
	Table->AddSlot().AutoWidth()[Rows];
	Root->AddSlot().AutoHeight().Padding(0, 0, 0, 8)[LOStyle::Card(Table, FLinearColor(0.02f, 0.14f, 0.06f), 12.f)];
	Root->AddSlot().AutoHeight()[LOStyle::Label(FText::Format(LOCTEXT("CsPays", "A number pays 35 to 1, a dozen 2 to 1, the rest even money. Zero beats every outside bet. Limits {0} to {1}. Chips are seized on arrest like cash."), Dollars(LOCasino::MinStake), Dollars(LOCasino::MaxStake)), 11, LOStyle::Dim)];

	Root->AddSlot().AutoHeight().Padding(0, 14, 0, 0)[MakeButton(LOCTEXT("CsLeave", "Leave the table"), [this]() { Controller->SetPage(ELOMenuPage::None); })];
}

#undef LOCTEXT_NAMESPACE
