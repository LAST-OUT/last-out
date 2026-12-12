// LAST OUT - the blackjack page (North Plaza, safe area): chips, stake, the dealer's cards and yours, hit / stand / double.
#include "Player/LOPlayerController.h"
#include "Player/LOPlayerState.h"
#include "Profile/LOProfile.h"
#include "Styling/CoreStyle.h"
#include "UI/LOStyle.h"
#include "UI/SLOMenu.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "LastOut"

namespace
{
	const FLinearColor Felt(0.03f, 0.2f, 0.09f);
	const FLinearColor CardFace(0.93f, 0.91f, 0.86f);
	const FLinearColor CardBack(0.42f, 0.06f, 0.05f);
	const FLinearColor SuitRed(0.72f, 0.05f, 0.04f);
	const FLinearColor SuitBlack(0.05f, 0.05f, 0.06f);

	FText BjDollars(int64 Amount) { return FText::Format(LOCTEXT("BjDollars", "${0}"), FText::AsNumber(Amount)); }

	TSharedRef<SWidget> Fill(FLinearColor Color) { return SNew(SImage).Image(FCoreStyle::Get().GetBrush("WhiteBrush")).ColorAndOpacity(Color); }

	/** One playing card. 255 is face down. Suits: 0 spades, 1 hearts, 2 diamonds, 3 clubs. */
	TSharedRef<SWidget> Card(uint8 Value)
	{
		const float W = 86.f, H = 124.f;
		if (Value > 51)
		{
			return SNew(SBox).WidthOverride(W).HeightOverride(H)
			[
				SNew(SOverlay)
				+ SOverlay::Slot()[Fill(CardFace)]
				+ SOverlay::Slot().Padding(5)[Fill(CardBack)]
				+ SOverlay::Slot().Padding(5)[SNew(SImage).Image(LOStyle::Brush("Camo")).ColorAndOpacity(FLinearColor(1.f, 1.f, 1.f, 0.18f))]
				+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)[SNew(SBox).WidthOverride(40.f).HeightOverride(40.f)[SNew(SImage).Image(LOStyle::Icon("Mask")).ColorAndOpacity(FLinearColor(0.95f, 0.8f, 0.5f, 0.8f))]]
			];
		}
		static const TCHAR* Ranks[] = { TEXT("A"), TEXT("2"), TEXT("3"), TEXT("4"), TEXT("5"), TEXT("6"), TEXT("7"), TEXT("8"), TEXT("9"), TEXT("10"), TEXT("J"), TEXT("Q"), TEXT("K") };
		static const TCHAR* Suits[] = { TEXT("♠"), TEXT("♥"), TEXT("♦"), TEXT("♣") };
		const int32 Suit = Value / 13;
		const FLinearColor Ink = Suit == 1 || Suit == 2 ? SuitRed : SuitBlack;
		const FText Rank = FText::FromString(Ranks[Value % 13]);
		const FText Pip = FText::FromString(Suits[Suit]);
		return SNew(SBox).WidthOverride(W).HeightOverride(H)
		[
			SNew(SOverlay)
			+ SOverlay::Slot()[Fill(CardFace)]
			+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(8, 4)
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight()[SNew(STextBlock).Text(Rank).Font(LOStyle::Heading(24)).ColorAndOpacity(Ink)]
				+ SVerticalBox::Slot().AutoHeight()[SNew(STextBlock).Text(Pip).Font(LOStyle::Body(18)).ColorAndOpacity(Ink)]
			]
			+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center).Padding(0, 18, 0, 0)[SNew(STextBlock).Text(Pip).Font(LOStyle::Body(44)).ColorAndOpacity(Ink)]
		];
	}

	TSharedRef<SWidget> Hand(const TArray<uint8>& Cards)
	{
		TSharedRef<SHorizontalBox> Row = SNew(SHorizontalBox);
		for (const uint8 Value : Cards)
		{
			Row->AddSlot().AutoWidth().Padding(0, 0, 10, 0)[Card(Value)];
		}
		if (Cards.IsEmpty())
		{
			Row->AddSlot().AutoWidth()[SNew(SBox).WidthOverride(86.f).HeightOverride(124.f)[Fill(FLinearColor(1.f, 1.f, 1.f, 0.05f))]];
		}
		return Row;
	}
}

void SLOMenu::BuildBlackjack(TSharedRef<SVerticalBox> Root)
{
	const ALOPlayerState* PS = Controller->GetPlayerState<ALOPlayerState>();
	const FLOBlackjackHand& H = PS->Blackjack;
	const int64 Stake = Controller->RouletteStake;
	const bool bPlaying = !H.bDone;
	auto Move = [this, Stake](ELOBlackjackAction Action) { Controller->ServerBlackjack(uint8(Action), Stake); };
	auto Exchange = [this](ELOMoneyAction Action, int64 Amount) { Controller->ServerMoney(uint8(Action), Amount); };

	Root->AddSlot().AutoHeight().Padding(0, 0, 0, 10)[LOStyle::PageTitle(LOCTEXT("BjTitle", "Blackjack"), LOCTEXT("BjKicker", "BEAT THE DEALER WITHOUT GOING OVER 21."))];

	TSharedRef<SHorizontalBox> Top = SNew(SHorizontalBox);
	Top->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, 10, 0)[LOStyle::Chip("Cash", BjDollars(PS->Currency), LOStyle::Money)];
	Top->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, 24, 0)[LOStyle::Chip("Chip", FText::Format(LOCTEXT("BjChips", "{0} in chips"), BjDollars(PS->Chips)), LOStyle::Accent)];
	Top->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, 8, 0)[MakeButton(LOCTEXT("BjBuy", "Buy $1,000"), [Exchange]() { Exchange(ELOMoneyAction::BuyChips, 1000); })];
	Top->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, 8, 0)[MakeButton(LOCTEXT("BjBuyAll", "All cash to chips"), [Exchange]() { Exchange(ELOMoneyAction::BuyChips, 0); })];
	Top->AddSlot().AutoWidth().VAlign(VAlign_Center)[MakeButton(LOCTEXT("BjCash", "Cash out all chips"), [Exchange]() { Exchange(ELOMoneyAction::CashChips, 0); })];
	Root->AddSlot().AutoHeight().Padding(0, 0, 0, 12)[Top];

	// The felt: dealer above, you below, and the result in the middle.
	const int32 Mine = LOBlackjack::Value(H.Player), Theirs = LOBlackjack::Value(H.Dealer);
	FText Result = LOCTEXT("BjPlace", "Pick a stake and deal.");
	FLinearColor ResultColor = LOStyle::Sand;
	if (H.Round > 0 && H.bDone)
	{
		const bool bWin = H.Returned > H.Stake, bPush = H.Returned == H.Stake;
		Result = bWin ? FText::Format(LOBlackjack::IsBlackjack(H.Player) ? LOCTEXT("BjWinBJ", "BLACKJACK! +{0}") : LOCTEXT("BjWinT", "YOU WIN +{0}"), BjDollars(H.Returned - H.Stake))
			: bPush ? LOCTEXT("BjPushT", "PUSH. STAKE BACK") : Mine > 21 ? FText::Format(LOCTEXT("BjBust", "BUST -{0}"), BjDollars(H.Stake)) : FText::Format(LOCTEXT("BjLoseT", "DEALER WINS -{0}"), BjDollars(H.Stake));
		ResultColor = bWin ? LOStyle::Money : bPush ? LOStyle::Sand : LOStyle::Danger;
	}
	else if (bPlaying)
	{
		Result = FText::Format(LOCTEXT("BjInPlay", "{0} on the table{1}"), BjDollars(H.Stake), H.bDoubled ? LOCTEXT("BjDoubledT", " (doubled)") : FText::GetEmpty());
	}
	const FText DealerLabel = H.Dealer.IsEmpty() ? LOCTEXT("BjDealer", "DEALER") : bPlaying ? FText::Format(LOCTEXT("BjDealerShow", "DEALER  shows {0}"), Theirs) : FText::Format(LOCTEXT("BjDealerHas", "DEALER  {0}"), Theirs);
	const FText YouLabel = H.Player.IsEmpty() ? LOCTEXT("BjYou", "YOU") : FText::Format(LOCTEXT("BjYouHas", "YOU  {0}"), Mine);

	TSharedRef<SVerticalBox> Table = SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 6)[LOStyle::HeadingText(DealerLabel, 18, LOStyle::Text)]
		+ SVerticalBox::Slot().AutoHeight()[Hand(H.Dealer)]
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 14).HAlign(HAlign_Center)[SNew(STextBlock).Text(Result).Font(LOStyle::Title(30)).ColorAndOpacity(ResultColor)]
		+ SVerticalBox::Slot().AutoHeight()[Hand(H.Player)]
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 6, 0, 0)[LOStyle::HeadingText(YouLabel, 18, Mine > 21 ? LOStyle::Danger : LOStyle::Text)];
	Root->AddSlot().AutoHeight().Padding(0, 0, 0, 12)
	[
		SNew(SBox).WidthOverride(760.f)
		[
			SNew(SOverlay)
			+ SOverlay::Slot()[Fill(Felt)]
			+ SOverlay::Slot()[SNew(SImage).Image(LOStyle::Brush("Grime")).ColorAndOpacity(FLinearColor(0.f, 0.f, 0.f, 0.3f))]
			+ SOverlay::Slot().Padding(20)[Table]
		]
	];

	// Moves. Between hands: stake and deal. During a hand: hit, stand, double.
	TSharedRef<SHorizontalBox> Moves = SNew(SHorizontalBox);
	if (bPlaying)
	{
		Moves->AddSlot().AutoWidth().Padding(0, 0, 8, 0)[LOStyle::SlantButton(LOCTEXT("BjHit", "Hit"), [Move]() { Move(ELOBlackjackAction::Hit); }, true, 18)];
		Moves->AddSlot().AutoWidth().Padding(0, 0, 8, 0)[LOStyle::SlantButton(LOCTEXT("BjStand", "Stand"), [Move]() { Move(ELOBlackjackAction::Stand); }, true, 18)];
		if (H.Player.Num() == 2)
		{
			Moves->AddSlot().AutoWidth()[LOStyle::SlantButton(FText::Format(LOCTEXT("BjDouble", "Double (+{0})"), BjDollars(H.Stake)), [Move]() { Move(ELOBlackjackAction::Double); }, PS->Chips >= H.Stake, 18)];
		}
	}
	else
	{
		Moves->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, 12, 0)[LOStyle::HeadingText(LOCTEXT("BjStake", "STAKE"), 15, LOStyle::Sand)];
		for (const int64 Amount : { int64(100), int64(1000), int64(5000), int64(25000), LOCasino::MaxStake })
		{
			Moves->AddSlot().AutoWidth().Padding(0, 0, 6, 0)[LOStyle::SlantButton(BjDollars(Amount), [this, Amount]() { Controller->RouletteStake = Amount; }, Stake == Amount, 15)];
		}
		Moves->AddSlot().AutoWidth().Padding(12, 0, 0, 0)[LOStyle::SlantButton(LOCTEXT("BjDeal", "Deal"), [Move]() { Move(ELOBlackjackAction::Deal); }, PS->Chips >= Stake, 18, "Chip")];
	}
	Root->AddSlot().AutoHeight().Padding(0, 0, 0, 8)[Moves];
	Root->AddSlot().AutoHeight()[LOStyle::Label(FText::Format(LOCTEXT("BjRules", "Dealer stands on 17. Blackjack pays 3 to 2, a win pays even money. Double on your first two cards. One deck, shuffled every hand. Limits {0} to {1}."), BjDollars(LOCasino::MinStake), BjDollars(LOCasino::MaxStake)), 11, LOStyle::Dim)];
	Root->AddSlot().AutoHeight().Padding(0, 14, 0, 0)[MakeButton(LOCTEXT("BjLeave", "Leave the table"), [this]() { Controller->SetPage(ELOMenuPage::None); })];
}

#undef LOCTEXT_NAMESPACE
