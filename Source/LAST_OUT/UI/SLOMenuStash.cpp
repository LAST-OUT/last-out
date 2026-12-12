// LAST OUT - the Cash Stash page at the safe-area stash terminal: a grid of $25k stacks, one row open to start.
#include "Player/LOPlayerController.h"
#include "Player/LOPlayerState.h"
#include "Profile/LOProfile.h"
#include "UI/LOStyle.h"
#include "UI/SLOMenu.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SUniformGridPanel.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"

#define LOCTEXT_NAMESPACE "LastOut"

static FText StashDollars(int64 Amount) { return FText::Format(LOCTEXT("StDollars", "${0}"), FText::AsNumber(Amount)); }

/** One cell: filled (a full or part stack), open and empty, or locked. */
static TSharedRef<SWidget> StashCell(int64 InCell, bool bLocked)
{
	const bool bFilled = InCell > 0;
	const FLinearColor Fill = bLocked ? FLinearColor(0.05f, 0.05f, 0.045f) : bFilled ? FLinearColor(0.11f, 0.16f, 0.09f) : LOStyle::Field;
	TSharedRef<SOverlay> Inside = SNew(SOverlay);
	if (bLocked)
	{
		Inside->AddSlot().HAlign(HAlign_Center).VAlign(VAlign_Center)[SNew(SBox).WidthOverride(30.f).HeightOverride(30.f)[SNew(SImage).Image(LOStyle::Icon("Lock")).ColorAndOpacity(FLinearColor(0.35f, 0.33f, 0.3f))]];
	}
	else if (bFilled)
	{
		Inside->AddSlot().HAlign(HAlign_Center).VAlign(VAlign_Center).Padding(0, 0, 0, 14)[SNew(SBox).WidthOverride(44.f).HeightOverride(44.f)[SNew(SImage).Image(LOStyle::Icon("Cash")).ColorAndOpacity(LOStyle::Money)]];
		Inside->AddSlot().HAlign(HAlign_Center).VAlign(VAlign_Bottom).Padding(0, 0, 0, 4)[LOStyle::Label(StashDollars(InCell), 10, InCell < LOStash::StackSize ? LOStyle::Sand : LOStyle::Money)];
	}
	return SNew(SBox).WidthOverride(86.f).HeightOverride(86.f)
	[
		SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor(bFilled ? LOStyle::Money * 0.5f : FLinearColor(0.2f, 0.2f, 0.18f)).Padding(1.f)
		[
			SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor(Fill).Padding(0)[Inside]
		]
	];
}

void SLOMenu::BuildStash(TSharedRef<SVerticalBox> Root)
{
	const ALOPlayerState* PS = Controller->GetPlayerState<ALOPlayerState>();
	const int32 Rows = FMath::Clamp(PS->StashRows, 1, LOStash::MaxRows);
	auto Act = [this](ELOStashAction Action, int64 Amount) { Controller->ServerStash(uint8(Action), Amount); };

	TSharedRef<SHorizontalBox> Head = SNew(SHorizontalBox);
	Head->AddSlot().AutoWidth().VAlign(VAlign_Bottom).Padding(0, 0, 30, 0)[LOStyle::PageTitle(LOCTEXT("StTitle", "Cash Stash"), LOCTEXT("StKicker", "ROOK KEEPS IT. NO BADGE GETS NEAR IT."))];
	Head->AddSlot().AutoWidth().VAlign(VAlign_Bottom).Padding(0, 0, 0, 10)[LOStyle::Chip("Cash", StashDollars(PS->Stash), LOStyle::Money)];
	Root->AddSlot().AutoHeight().Padding(0, 0, 0, 10)[Head];

	// The grid: six stacks a row, filled from the top left; rows not bought yet are locked.
	TSharedRef<SUniformGridPanel> Grid = SNew(SUniformGridPanel).SlotPadding(FMargin(3.f));
	int64 Left = PS->Stash;
	for (int32 Row = 0; Row < LOStash::MaxRows; ++Row)
	{
		for (int32 Col = 0; Col < LOStash::RowCells; ++Col)
		{
			const bool bLocked = Row >= Rows;
			const int64 InCell = bLocked ? 0 : FMath::Min(Left, LOStash::StackSize);
			Left -= InCell;
			Grid->AddSlot(Col, Row)[StashCell(InCell, bLocked)];
		}
	}
	TSharedRef<SVerticalBox> Box = SNew(SVerticalBox);
	Box->AddSlot().AutoHeight()[Grid];
	Box->AddSlot().AutoHeight().Padding(0, 10, 0, 0)[LOStyle::Label(FText::Format(LOCTEXT("StRoom", "{0} of {1} in use. Each cell holds a {2} stack."),
		StashDollars(PS->Stash), StashDollars(LOStash::Capacity(Rows)), StashDollars(LOStash::StackSize)), 11, LOStyle::Dim)];
	Root->AddSlot().AutoHeight().Padding(0, 0, 0, 10)[LOStyle::Card(Box)];

	TSharedRef<SHorizontalBox> Wallet = SNew(SHorizontalBox);
	Wallet->AddSlot().AutoWidth().Padding(0, 0, 10, 0)[LOStyle::Chip("Cash", StashDollars(PS->Currency), LOStyle::Money)];
	Wallet->AddSlot().AutoWidth().VAlign(VAlign_Center)[LOStyle::Label(LOCTEXT("StRisk", "On you, at risk: an arrest takes a quarter. In the stash, nobody can touch it."), 11, LOStyle::Dim)];
	Root->AddSlot().AutoHeight().Padding(0, 0, 0, 12)[Wallet];

	TSharedRef<SHorizontalBox> Buttons = SNew(SHorizontalBox);
	Buttons->AddSlot().AutoWidth().Padding(0, 0, 8, 0)[LOStyle::BigButton(LOCTEXT("StPutAll", "Stash all cash"), [Act]() { Act(ELOStashAction::Deposit, 0); })];
	Buttons->AddSlot().AutoWidth().Padding(0, 0, 8, 0)[MakeButton(FText::Format(LOCTEXT("StPutOne", "Stash one stack ({0})"), StashDollars(LOStash::StackSize)), [Act]() { Act(ELOStashAction::Deposit, LOStash::StackSize); })];
	Buttons->AddSlot().AutoWidth().Padding(0, 0, 8, 0)[MakeButton(LOCTEXT("StTakeOne", "Take one stack"), [Act]() { Act(ELOStashAction::Take, LOStash::StackSize); })];
	Buttons->AddSlot().AutoWidth()[MakeButton(LOCTEXT("StTakeAll", "Take all"), [Act]() { Act(ELOStashAction::Take, 0); })];
	Root->AddSlot().AutoHeight().Padding(0, 0, 0, 10)[Buttons];

	const int64 Price = LOStash::NextRowPrice(Rows);
	if (Price > 0)
	{
		Root->AddSlot().AutoHeight().Padding(0, 0, 0, 4)[MakeButton(FText::Format(LOCTEXT("StRow", "Open row {0} for {1} (+{2} room)"), Rows + 1, StashDollars(Price), StashDollars(LOStash::RowCells * LOStash::StackSize)),
			[Act]() { Act(ELOStashAction::AddRow, 0); })];
	}
	else
	{
		Root->AddSlot().AutoHeight().Padding(0, 0, 0, 4)[LOStyle::Label(LOCTEXT("StFull", "Every row is open."), 11, LOStyle::Dim)];
	}
	Root->AddSlot().AutoHeight().Padding(0, 10, 0, 0)[MakeButton(LOCTEXT("StBack", "Leave"), [this]() { Controller->SetPage(ELOMenuPage::None); })];
}

#undef LOCTEXT_NAMESPACE
