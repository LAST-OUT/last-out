// LAST OUT - the house wardrobe: hair and clothes, worn at once. Face, eyes and skin stay as made in the main menu.
#include "Player/LOBody.h"
#include "Player/LOPlayerController.h"
#include "Player/LOPlayerState.h"
#include "Player/LOUserSettings.h"
#include "Styling/CoreStyle.h"
#include "UI/LOStyle.h"
#include "UI/SLOMenu.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"

#define LOCTEXT_NAMESPACE "LastOut"

void SLOMenu::BuildWardrobe(TSharedRef<SVerticalBox> Root)
{
	const ALOPlayerState* PS = Controller->GetPlayerState<ALOPlayerState>();
	const FLOStyle Style = FLOStyle::Unpack(PS->Style);
	Root->AddSlot().AutoHeight().Padding(0, 0, 0, 12)[LOStyle::PageTitle(LOCTEXT("WdTitle", "Wardrobe"), LOCTEXT("WdKicker", "HAIR AND CLOTHES. YOU WEAR IT AS YOU PICK."))];

	// Each pick goes to the server at once, and into the saved look so the next join keeps it.
	auto Change = [this](TFunction<void(FLOStyle&)> Edit)
	{
		const ALOPlayerState* Me = Controller->GetPlayerState<ALOPlayerState>();
		FLOStyle Next = FLOStyle::Unpack(Me ? Me->Style : 0);
		Edit(Next);
		ULOUserSettings& Saved = ULOUserSettings::Get();
		FLOStyle Local = FLOStyle::Unpack(Saved.Style);
		Local.Hair = Next.Hair;
		Local.HairColor = Next.HairColor;
		Local.Beard = Next.Beard;
		Local.Top = Next.Top;
		Local.Bottom = Next.Bottom;
		Saved.Style = Local.Pack();
		Saved.SaveConfig();
		Controller->ServerWardrobe(Next.Pack());
	};
	auto Line = [&Root](const FText& Label, TSharedRef<SWidget> Content)
	{
		Root->AddSlot().AutoHeight().Padding(0, 4)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[SNew(SBox).WidthOverride(140.f)[LOStyle::HeadingText(Label, 14, LOStyle::Dim)]]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[Content]
		];
	};
	auto Words = [](const TArray<FText>& Names, int32 On, TFunction<void(int32)> Pick)
	{
		TSharedRef<SHorizontalBox> Row = SNew(SHorizontalBox);
		for (int32 Index = 0; Index < Names.Num(); ++Index)
		{
			Row->AddSlot().AutoWidth().Padding(0, 0, 4, 0)[LOStyle::SlantButton(Names[Index], [Pick, Index]() { Pick(Index); }, On == Index, 13)];
		}
		return Row;
	};
	// Swatches are shown a little brighter than the cloth renders, as in the main menu.
	auto Swatches = [](int32 Count, int32 On, TFunction<FLinearColor(int32)> ColorOf, TFunction<void(int32)> Pick, float Gain)
	{
		TSharedRef<SHorizontalBox> Row = SNew(SHorizontalBox);
		for (int32 Index = 0; Index < Count; ++Index)
		{
			const FLinearColor Shown = (ColorOf(Index) * Gain).GetClamped(0.f, 1.f).CopyWithNewOpacity(1.f);
			Row->AddSlot().AutoWidth().Padding(0, 0, 5, 0)
			[
				SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor(On == Index ? LOStyle::Accent : FLinearColor(0.05f, 0.055f, 0.04f)).Padding(2)
				[
					SNew(SButton).IsFocusable(false).ButtonStyle(&LOStyle::ButtonStyle()).ContentPadding(0).OnClicked_Lambda([Pick, Index]() { Pick(Index); return FReply::Handled(); })
					[SNew(SBox).WidthOverride(34.f).HeightOverride(34.f)[SNew(SImage).Image(FCoreStyle::Get().GetBrush("WhiteBrush")).ColorAndOpacity(Shown)]]
				]
			];
		}
		return Row;
	};

	Line(LOCTEXT("WdHair", "Hair"), Words({ LOCTEXT("WdShort", "Short"), LOCTEXT("WdCurls", "Curls"), LOCTEXT("WdBob", "Bob"), LOCTEXT("WdTail", "Tail"), LOCTEXT("WdLong", "Long"), LOCTEXT("WdBald", "None") },
		Style.Hair - 1, [Change](int32 I) { Change([I](FLOStyle& S) { S.Hair = I + 1; }); }));
	Line(LOCTEXT("WdHairCol", "Hair colour"), Swatches(FLOStyle::HairColors, Style.HairColor - 1, [](int32 I) { return FLOStyle::HairColorOf(I + 1); }, [Change](int32 I) { Change([I](FLOStyle& S) { S.HairColor = I + 1; }); }, 3.5f));
	if (PS->Body == 0)
	{
		Line(LOCTEXT("WdBeard", "Stubble"), Words({ LOCTEXT("WdBeardNone", "None"), LOCTEXT("WdBeardLight", "Light"), LOCTEXT("WdBeardMid", "Medium"), LOCTEXT("WdBeardHeavy", "Heavy") },
			Style.Beard - 1, [Change](int32 I) { Change([I](FLOStyle& S) { S.Beard = I + 1; }); }));
	}
	Line(LOCTEXT("WdTop", "Shirt"), Swatches(FLOStyle::Tops, Style.Top - 1, [](int32 I) { return FLOStyle::TopColorOf(I + 1); }, [Change](int32 I) { Change([I](FLOStyle& S) { S.Top = I + 1; }); }, 3.f));
	Line(LOCTEXT("WdBottom", "Trousers"), Swatches(FLOStyle::Bottoms, Style.Bottom - 1, [](int32 I) { return FLOStyle::BottomColorOf(I + 1); }, [Change](int32 I) { Change([I](FLOStyle& S) { S.Bottom = I + 1; }); }, 3.f));
	Root->AddSlot().AutoHeight().Padding(0, 10, 0, 0)[LOStyle::Label(LOCTEXT("WdHelp", "Raiders wear the same shirt a shade darker under their gear. Face, eyes and skin are set in the main menu."), 11, LOStyle::Dim)];
	Root->AddSlot().AutoHeight().Padding(0, 14, 0, 0)[MakeButton(LOCTEXT("WdDone", "Done"), [this]() { Controller->SetPage(ELOMenuPage::None); })];
}

#undef LOCTEXT_NAMESPACE
