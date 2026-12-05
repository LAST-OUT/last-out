// LAST OUT - the Operation Board in every house: a corkboard of lifetime feats toward the biggest job.
// Each step is a pinned photo, dark with a "?" until done. Claimed rewards are permanent cosmetics, kept through wipes.
#include "Player/LOPlayerController.h"
#include "Player/LOPlayerState.h"
#include "Profile/LOProfile.h"
#include "Styling/CoreStyle.h"
#include "UI/LOStyle.h"
#include "UI/SLOMenu.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "LastOut"

namespace
{
	struct FBoardText
	{
		FName Icon;
		FText Caption;
		FText Task;
		FText Reward;
	};

	/** Same order as LOBoard::Steps(). */
	const FBoardText& StepText(int32 Step)
	{
		static const TArray<FBoardText> Texts = {
			{ "Target", LOCTEXT("BoRecon", "Case the city"), LOCTEXT("BoReconT", "Raid 10 targets anywhere in Ashford Reach."), LOCTEXT("BoReconR", "RECON patch") },
			{ "Tablet", LOCTEXT("BoHack", "Kill the alarms?"), LOCTEXT("BoHackT", "Cut 3 alarm panels before a job."), LOCTEXT("BoHackR", "WIRE CUTTER charm") },
			{ "Key", LOCTEXT("BoKeys", "Every key in town"), LOCTEXT("BoKeysT", "Open 3 key rooms in the Underworks."), LOCTEXT("BoKeysR", "KEYRING charm") },
			{ "Drill", LOCTEXT("BoDrill", "Need a huge drill!"), LOCTEXT("BoDrillT", "Drill 3 safes or vault doors."), LOCTEXT("BoDrillR", "DRILLER mask") },
			{ "Gold", LOCTEXT("BoGold", "Those shiny bars..."), LOCTEXT("BoGoldT", "Open the gold key room."), LOCTEXT("BoGoldR", "INGOT vehicle livery") },
			{ "Washer", LOCTEXT("BoDebt", "Clean money"), LOCTEXT("BoDebtT", "Launder $100,000 in total."), LOCTEXT("BoDebtR", "LEDGER tattoo") },
			{ "Handcuffs", LOCTEXT("BoTime", "Do the time"), LOCTEXT("BoTimeT", "Spend an hour in the holding cell, all told."), LOCTEXT("BoTimeR", "SILENCE mask") },
			{ "Roulette", LOCTEXT("BoLuck", "Lucky night"), LOCTEXT("BoLuckT", "Win 10 rounds at the Black Perch casino: roulette or blackjack."), LOCTEXT("BoLuckR", "LOADED DICE charm") },
			{ "Mask", LOCTEXT("BoBoss", "Who runs the city now?"), LOCTEXT("BoBossT", "Claim every other step on this board."), LOCTEXT("BoBossR", "LAST OUT signature mask") },
		};
		return Texts.IsValidIndex(Step) ? Texts[Step] : Texts.Last();
	}

	const FLinearColor Cork(0.23f, 0.145f, 0.07f);
	const FLinearColor Photo(0.86f, 0.83f, 0.76f);
	const FLinearColor BoardInk(0.06f, 0.06f, 0.08f);
	const FLinearColor Marker(0.62f, 0.05f, 0.04f);

	TSharedRef<SWidget> BoardFill(FLinearColor Color)
	{
		return SNew(SImage).Image(FCoreStyle::Get().GetBrush("WhiteBrush")).ColorAndOpacity(Color);
	}
}

void SLOMenu::BuildBoard(TSharedRef<SVerticalBox> Root)
{
	const ALOPlayerState* PS = Controller->GetPlayerState<ALOPlayerState>();
	Root->AddSlot().AutoHeight().Padding(0, 0, 0, 8)[LOStyle::PageTitle(LOCTEXT("BoTitle", "Operation Board"), LOCTEXT("BoKicker", "THE BIGGEST JOB IN THE CITY. EVERY STEP PAYS FOR LIFE."))];
	int32 Claimed = 0;
	for (int32 Step = 0; Step < LOBoard::Steps().Num(); ++Step)
	{
		Claimed += LOBoard::IsClaimed(PS->Cosmetics, Step) ? 1 : 0;
	}
	Root->AddSlot().AutoHeight().Padding(0, 0, 0, 12)
	[
		SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth().Padding(0, 0, 10, 0)[LOStyle::Chip("Infamy", FText::Format(LOCTEXT("BoInfamy", "Infamy {0}"), FText::AsNumber(PS->CompletedExtractions)), LOStyle::Infamy)]
		+ SHorizontalBox::Slot().AutoWidth()[LOStyle::Chip("Star", FText::Format(LOCTEXT("BoCount", "{0} of {1} rewards"), FText::AsNumber(Claimed), FText::AsNumber(LOBoard::Steps().Num())), LOStyle::Accent)]
	];

	// One pinned photo per step.
	auto Polaroid = [this, PS](int32 Step, float Width, float Art) -> TSharedRef<SWidget>
	{
		const FBoardText& Text = StepText(Step);
		const int64 Have = LOBoard::Progress(PS->Feats, PS->Cosmetics, Step), Goal = LOBoard::Goal(Step);
		const bool bClaimed = LOBoard::IsClaimed(PS->Cosmetics, Step), bReady = !bClaimed && Have >= Goal;
		const bool bMoney = LOBoard::Steps()[Step].Feat == LOBoard::Laundered, bTime = LOBoard::Steps()[Step].Feat == LOBoard::CellSeconds;
		const FText Count = bMoney ? FText::Format(LOCTEXT("BoMoney", "${0} / ${1}"), FText::AsNumber(Have), FText::AsNumber(Goal))
			: bTime ? FText::Format(LOCTEXT("BoMinutes", "{0} / {1} min"), FText::AsNumber(Have / 60), FText::AsNumber(Goal / 60))
			: FText::Format(LOCTEXT("BoProgress", "{0} / {1}"), FText::AsNumber(Have), FText::AsNumber(Goal));
		// Until it is done the photo is a dark silhouette with a question mark.
		const FLinearColor Shot = bClaimed ? FLinearColor(0.16f, 0.2f, 0.13f) : bReady ? FLinearColor(0.12f, 0.16f, 0.1f) : FLinearColor(0.035f, 0.035f, 0.04f);
		const FLinearColor Figure = bClaimed ? LOStyle::Accent : bReady ? LOStyle::Money : FLinearColor(0.11f, 0.11f, 0.12f);

		TSharedRef<SVerticalBox> Body = SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
			[
				SNew(SBox).WidthOverride(Width - 20.f).HeightOverride(Art)
				[
					SNew(SOverlay)
					+ SOverlay::Slot()[BoardFill(Shot)]
					+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)[SNew(SBox).WidthOverride(Art * 0.62f).HeightOverride(Art * 0.62f)[SNew(SImage).Image(LOStyle::Icon(Text.Icon)).ColorAndOpacity(Figure)]]
					+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Top).Padding(6)
					[
						SNew(STextBlock).Text(bClaimed ? FText::GetEmpty() : FText::FromString(TEXT("?"))).Font(LOStyle::Title(int32(Art * 0.3f))).ColorAndOpacity(bReady ? LOStyle::Money : FLinearColor(0.5f, 0.5f, 0.52f))
					]
				]
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(2, 6, 2, 0)[SNew(STextBlock).Text(Text.Caption).Font(LOStyle::Heading(17)).ColorAndOpacity(Marker)]
			+ SVerticalBox::Slot().AutoHeight().Padding(2, 2, 2, 0)[SNew(STextBlock).Text(Text.Task).Font(LOStyle::Body(10)).ColorAndOpacity(BoardInk).AutoWrapText(true)]
			+ SVerticalBox::Slot().AutoHeight().Padding(2, 4, 2, 0)
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)[SNew(STextBlock).Text(Count).Font(LOStyle::Heading(13)).ColorAndOpacity(BoardInk)]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[SNew(SBox).WidthOverride(16.f).HeightOverride(16.f)[SNew(SImage).Image(LOStyle::Icon("Star")).ColorAndOpacity(bClaimed ? LOStyle::Accent : FLinearColor(0.3f, 0.28f, 0.25f))]]
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(2, 2, 2, 0)
			[
				SNew(STextBlock).Text(FText::Format(LOCTEXT("BoReward", "Reward: {0}  +{1} Infamy"), Text.Reward, FText::AsNumber(LOBoard::Steps()[Step].Infamy))).Font(LOStyle::Body(10)).ColorAndOpacity(FLinearColor(0.25f, 0.22f, 0.2f)).AutoWrapText(true)
			];
		if (bReady)
		{
			Body->AddSlot().AutoHeight().Padding(0, 6, 0, 0)[LOStyle::SlantButton(LOCTEXT("BoClaim", "Claim"), [this, Step]() { Controller->ServerClaimBoard(Step); }, true, 14, "Star")];
		}
		else if (bClaimed && LOBoard::IsMask(LOBoard::Steps()[Step].Reward))
		{
			// Masks are worn when you mask up. Click again to go back to the plain one.
			const FName Reward = LOBoard::Steps()[Step].Reward;
			const bool bWorn = PS->WornMask == Reward;
			Body->AddSlot().AutoHeight().Padding(0, 6, 0, 0)[LOStyle::SlantButton(bWorn ? LOCTEXT("BoWorn", "Worn") : LOCTEXT("BoWear", "Wear"), [this, Reward, bWorn]() { Controller->ServerWearMask(bWorn ? NAME_None : Reward); }, bWorn, 13, "Mask")];
		}
		else if (bClaimed && !LOBoard::ExtraKind(LOBoard::Steps()[Step].Reward).IsEmpty())
		{
			// Charm, patch and tattoo show on you; the livery paints the vehicles you take out. Click again to take it off.
			const FName Reward = LOBoard::Steps()[Step].Reward;
			const bool bWorn = PS->WornExtras.Contains(Reward);
			const bool bLivery = LOBoard::ExtraKind(Reward) == TEXT("Livery");
			const FText Label = bLivery ? (bWorn ? LOCTEXT("BoPainted", "Painted") : LOCTEXT("BoPaint", "Paint")) : (bWorn ? LOCTEXT("BoWorn", "Worn") : LOCTEXT("BoWear", "Wear"));
			Body->AddSlot().AutoHeight().Padding(0, 6, 0, 0)[LOStyle::SlantButton(Label, [this, Reward]() { Controller->ServerWearMask(Reward); }, bWorn, 13, "Star")];
		}
		else if (bClaimed)
		{
			Body->AddSlot().AutoHeight().Padding(2, 6, 2, 0)[SNew(STextBlock).Text(LOCTEXT("BoDone", "DONE")).Font(LOStyle::Title(16)).ColorAndOpacity(Marker)];
		}
		// Tape strip on top, then the photo card.
		return SNew(SBox).WidthOverride(Width)
		[
			SNew(SOverlay)
			+ SOverlay::Slot().Padding(0, 8, 0, 0)
			[
				SNew(SOverlay)
				+ SOverlay::Slot()[BoardFill(Photo)]
				+ SOverlay::Slot().Padding(10, 12, 10, 10)[Body]
			]
			+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Top)[SNew(SBox).WidthOverride(54.f).HeightOverride(16.f)[BoardFill(FLinearColor(0.9f, 0.86f, 0.62f, 0.75f))]]
		];
	};

	const int32 Boss = LOBoard::Steps().Num() - 1;
	TSharedRef<SVerticalBox> Left = SNew(SVerticalBox), Right = SNew(SVerticalBox);
	TSharedRef<SHorizontalBox> TopRow = SNew(SHorizontalBox), BottomRow = SNew(SHorizontalBox);
	for (int32 Step = 0; Step < Boss; ++Step)
	{
		TSharedRef<SHorizontalBox> Row = Step < Boss / 2 ? TopRow : BottomRow;
		Row->AddSlot().AutoWidth().Padding(8, 0)[Polaroid(Step, 196.f, 92.f)];
	}

	Root->AddSlot().AutoHeight()
	[
		SNew(SBox).WidthOverride(1260.f)
		[
			SNew(SOverlay)
			+ SOverlay::Slot()[BoardFill(Cork)]
			+ SOverlay::Slot()[SNew(SImage).Image(LOStyle::Brush("Grime")).ColorAndOpacity(FLinearColor(0.f, 0.f, 0.f, 0.35f))]
			+ SOverlay::Slot().Padding(18)
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 12)[TopRow]
					+ SVerticalBox::Slot().AutoHeight()[BottomRow]
				]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(14, 0, 0, 0)
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 0, 0, 6)[SNew(STextBlock).Text(LOCTEXT("BoStencil", "OPERATION")).Font(LOStyle::Title(30)).ColorAndOpacity(FLinearColor(0.88f, 0.84f, 0.74f))]
					+ SVerticalBox::Slot().AutoHeight()[Polaroid(Boss, 250.f, 170.f)]
				]
			]
		]
	];
	Root->AddSlot().AutoHeight().Padding(0, 8, 0, 0)[LOStyle::Label(LOCTEXT("BoHelp", "Steps count everything you do, on every server. Rewards and Infamy are yours for good: no wipe takes them."), 11, LOStyle::Dim)];
	Root->AddSlot().AutoHeight().Padding(0, 10, 0, 0)[MakeButton(LOCTEXT("BoLeave", "Step back"), [this]() { Controller->SetPage(ELOMenuPage::None); })];
}

#undef LOCTEXT_NAMESPACE
