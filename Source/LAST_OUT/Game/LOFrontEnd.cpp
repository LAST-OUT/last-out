#include "Game/LOFrontEnd.h"

#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/SpotLightComponent.h"
#include "Engine/PointLight.h"
#include "Engine/SpotLight.h"
#include "Engine/StaticMeshActor.h"
#include "Misc/Paths.h"
#include "Widgets/Layout/SWrapBox.h"
#include "Components/CapsuleComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Core/LOTypes.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/StaticMesh.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Net/LOStateClient.h"
#include "Player/LOBody.h"
#include "TimerManager.h"
#include "Player/LOUserSettings.h"
#include "Profile/LOProfile.h"
#include "Styling/CoreStyle.h"
#include "UI/LOSettingsPanel.h"
#include "UI/LOStyle.h"
#include "UI/SLOMenu.h"
#include "UObject/ConstructorHelpers.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "LastOut"

static const TCHAR* OpeningMap = TEXT("/Game/LastOut/Maps/L_Opening");
static const TCHAR* FrontEndMap = TEXT("/Game/LastOut/Maps/L_FrontEnd");

static bool IsAutoTest()
{
#if UE_BUILD_SHIPPING
	return false;
#else
	// Scripted walk through every page and opening step, for tests.
	static const bool bOn = FParse::Param(FCommandLine::Get(), TEXT("LOFrontAuto"));
	return bOn;
#endif
}

// ---------------------------------------------------------------- Pages

class SLOFrontEnd : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SLOFrontEnd) {}
		SLATE_ARGUMENT(TWeakObjectPtr<ALOFrontEndController>, Controller)
		SLATE_ARGUMENT(FName, First)
	SLATE_END_ARGS()

	void Construct(const FArguments& Args)
	{
		Controller = Args._Controller;
		Show(Args._First);
	}

	virtual bool SupportsKeyboardFocus() const override { return true; }

	virtual FReply OnKeyDown(const FGeometry& Geometry, const FKeyEvent& Event) override
	{
		if (Event.GetKey() == EKeys::Escape && !Current.IsNone())
		{
			Show(NAME_None);
			return FReply::Handled();
		}
		return FReply::Unhandled();
	}

	/** Character page tab: 0 body, 1 hair, 2 clothes, 3 mark, 4 emotes. */
	void ShowTab(int32 NewTab)
	{
		Tab = NewTab;
		Show(TEXT("Character"));
	}

	void Show(FName Page)
	{
		Current = Page;
		if (Controller.IsValid())
		{
			Controller->ShowScene(Page == TEXT("Character"));
		}
		if (Page == TEXT("Character"))
		{
			ChildSlot[BuildCharacter()];
			return;
		}
		if (Page.IsNone() || (Page != TEXT("Servers") && Page != TEXT("Settings")))
		{
			Current = NAME_None;
			ChildSlot[BuildTitle()];
			return;
		}
		TSharedRef<SVerticalBox> Root = SNew(SVerticalBox);
		if (Page == TEXT("Servers")) { BuildServers(Root); }
		else { BuildSettings(Root); }
		ChildSlot
		[
			SNew(SOverlay)
			+ SOverlay::Slot().HAlign(HAlign_Left)[SNew(SBox).WidthOverride(1150.f)[SNew(SImage).Image(LOStyle::Brush("FadeLeft"))]]
			+ SOverlay::Slot()[SNew(SImage).Image(LOStyle::Brush("Vignette")).ColorAndOpacity(FLinearColor(1, 1, 1, 0.6f))]
			+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Center).Padding(70, 0, 0, 40)[SNew(SBox).WidthOverride(560.f)[Root]]
			+ SOverlay::Slot().VAlign(VAlign_Bottom)[Footer()]
		];
	}

private:
	// ---------------------------------------------------------------- Shared pieces

	TSharedRef<SWidget> Button(const FText& Label, TFunction<void()> Action, bool bOn = false)
	{
		return SNew(SBox).MinDesiredWidth(250.f)[LOStyle::SlantButton(Label, MoveTemp(Action), bOn, 18)];
	}

	/** Black strip along the bottom with ESC: back (on every page but the title). */
	TSharedRef<SWidget> Footer()
	{
		return SNew(SBox).HeightOverride(36.f)
			[
				SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor(FLinearColor(0.004f, 0.004f, 0.005f, 0.96f)).Padding(FMargin(30.f, 0.f)).VAlign(VAlign_Center)
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[LOStyle::KeyHint(LOCTEXT("EscKey", "Esc"), LOCTEXT("EscBack", "Back"), [this]() { Show(NAME_None); })]
					+ SHorizontalBox::Slot().FillWidth(1.f)
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[SNew(STextBlock).Text(LOCTEXT("Build", "LAST OUT  //  PRE-ALPHA")).Font(LOStyle::Heading(12)).ColorAndOpacity(LOStyle::Dim)]
				]
			];
	}

	/** Picture card on the title page: our own city shot, a white title on it and a lime line. */
	TSharedRef<SWidget> NewsCard(FName Picture, const FText& Head, const FText& Kicker, TFunction<void()> Action)
	{
		return SNew(SBox).WidthOverride(380.f).HeightOverride(206.f)
			[
				SNew(SButton).IsFocusable(false).ButtonStyle(&LOStyle::FlatStyle()).ButtonColorAndOpacity(FLinearColor(0.42f, 0.43f, 0.45f)).ContentPadding(2.f)
				.OnClicked_Lambda([Action = MoveTemp(Action)]() { Action(); return FReply::Handled(); })
				[
					SNew(SOverlay)
					+ SOverlay::Slot()[SNew(SImage).Image(LOStyle::Brush(Picture))]
					+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(12.f, 8.f)
					[
						SNew(SVerticalBox)
						+ SVerticalBox::Slot().AutoHeight()[SNew(STextBlock).Text(Head.ToUpper()).Font(LOStyle::Heading(30)).ColorAndOpacity(FLinearColor(0.97f, 0.97f, 0.95f)).ShadowOffset(FVector2D(2, 2)).ShadowColorAndOpacity(FLinearColor(0, 0, 0, 0.6f))]
						+ SVerticalBox::Slot().AutoHeight()[SNew(STextBlock).Text(Kicker.ToUpper()).Font(LOStyle::Heading(18)).ColorAndOpacity(LOStyle::Accent).ShadowOffset(FVector2D(1, 1)).ShadowColorAndOpacity(FLinearColor(0, 0, 0, 0.6f))]
					]
				]
			];
	}

	// ---------------------------------------------------------------- Title (the cell)

	TSharedRef<SWidget> BuildTitle()
	{
		const ULOUserSettings& User = ULOUserSettings::Get();
		const bool bMade = User.bCharacterMade;
		auto Go = [this, bMade]() { Show(bMade ? FName(TEXT("Servers")) : FName(TEXT("Character"))); };
		TSharedRef<SVerticalBox> Words = SNew(SVerticalBox);
		Words->AddSlot().AutoHeight().Padding(0, 6)[LOStyle::MenuWord(LOCTEXT("ChangeLook", "Character"), [this]() { Show(TEXT("Character")); }, 44)];
		Words->AddSlot().AutoHeight().Padding(0, 6)[LOStyle::MenuWord(LOCTEXT("ServerList", "Servers"), [this]() { Show(TEXT("Servers")); }, 44)];
		Words->AddSlot().AutoHeight().Padding(0, 6)[LOStyle::MenuWord(LOCTEXT("SettingsRow", "Settings"), [this]() { Show(TEXT("Settings")); }, 44)];
		Words->AddSlot().AutoHeight().Padding(0, 34, 0, 0);
		if (bMade)
		{
			Words->AddSlot().AutoHeight().Padding(0, 4)[LOStyle::MenuWord(LOCTEXT("Replay", "Intake again"), [this]() { Controller->StartOpening(); }, 30)];
		}
		Words->AddSlot().AutoHeight().Padding(0, 4)[LOStyle::MenuWord(LOCTEXT("Quit", "Quit game"), [this]() { Controller->ConsoleCommand(TEXT("quit")); }, 30)];

		const FText Server = FText::FromString(User.LastServer.IsNone() ? TEXT("NO SERVER YET") : User.LastServer.ToString().ToUpper());
		return SNew(SOverlay)
			// Only a soft shade behind the words: the cell carries the page.
			+ SOverlay::Slot().HAlign(HAlign_Left)[SNew(SBox).WidthOverride(900.f)[SNew(SImage).Image(LOStyle::Brush("FadeLeft")).ColorAndOpacity(FLinearColor(1, 1, 1, 0.8f))]]
			+ SOverlay::Slot()[SNew(SImage).Image(LOStyle::Brush("Vignette")).ColorAndOpacity(FLinearColor(1, 1, 1, 0.45f))]
			// Top left: who you are. Top right: a quality note and the server chip.
			+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(40, 34, 0, 0)
			[SNew(STextBlock).Text(FText::FromString(bMade ? User.PlayerName : TEXT("New recruit"))).Font(LOStyle::Heading(18)).ColorAndOpacity(FLinearColor(0.92f, 0.92f, 0.9f))]
			+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Top).Padding(0, 16, 30, 0)
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Right)[SNew(STextBlock).Text(LOCTEXT("Quality", "PRE-ALPHA. NOT THE FINAL LOOK OF THE GAME.")).Font(LOStyle::Heading(11)).ColorAndOpacity(LOStyle::Dim)]
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Right).Padding(0, 10, 0, 0)[LOStyle::Chip("Pin", Server, FLinearColor(0.9f, 0.9f, 0.88f))]
			]
			// The menu: big plain words on the left.
			+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Center).Padding(56, 0, 0, 90)[Words]
			// News on the right, as picture cards.
			+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Center).Padding(0, 0, 30, 110)
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 22)[NewsCard("News1", LOCTEXT("News1H", "Harbour Exchange"), LOCTEXT("News1K", "New job: bring a drill"), [this]() { Show(TEXT("Servers")); })]
				+ SVerticalBox::Slot().AutoHeight()[NewsCard("News2", LOCTEXT("News2H", "Three ways to live"), LOCTEXT("News2K", "Settler, Raider, BLUEFOR"), [this]() { Show(TEXT("Servers")); })]
			]
			// Bottom right: where you go, and the big lime button.
			+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Bottom).Padding(0, 0, 30, 40)
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Right).Padding(0, 0, 0, 8)
				[SNew(STextBlock).Text(bMade ? FText::Format(LOCTEXT("PlayAs", "PLAY AS {0}"), FText::FromString(User.PlayerName.ToUpper())) : LOCTEXT("FirstTime", "FIRST TIME: MAKE YOUR CHARACTER")).Font(LOStyle::Heading(14)).ColorAndOpacity(FLinearColor(0.85f, 0.85f, 0.83f))]
				+ SVerticalBox::Slot().AutoHeight()
				[
					SNew(SBox).WidthOverride(380.f).HeightOverride(82.f)
					[
						SNew(SButton).IsFocusable(false).ButtonStyle(&LOStyle::FlatStyle()).ButtonColorAndOpacity(LOStyle::Accent).HAlign(HAlign_Right).VAlign(VAlign_Center).ContentPadding(FMargin(0, 0, 26, 0))
						.OnClicked_Lambda([Go]() { Go(); return FReply::Handled(); })
						[SNew(STextBlock).Text(bMade ? LOCTEXT("Deploy", "DEPLOY") : LOCTEXT("Enlist", "ENLIST")).Font(LOStyle::Heading(46)).ColorAndOpacity(LOStyle::AccentText)]
					]
				]
			]
			+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Bottom).Padding(40, 0, 0, 22)[SNew(STextBlock).Text(LOCTEXT("BuildLine", "LAST OUT  //  PRE-ALPHA  //  SERVER AUTHORITATIVE")).Font(LOStyle::Heading(11)).ColorAndOpacity(LOStyle::Dim)];
	}

	// ---------------------------------------------------------------- Character (the studio)

	TSharedRef<SWidget> BuildCharacter()
	{
		ULOUserSettings& User = ULOUserSettings::Get();
		const FLOStyle Style = FLOStyle::Unpack(User.Style);
		const FSlateBrush* White = FCoreStyle::Get().GetBrush("WhiteBrush");
		TSharedRef<SVerticalBox> Root = SNew(SVerticalBox);
		auto Change = [](TFunction<void(FLOStyle&)> Edit)
		{
			ULOUserSettings& Saved = ULOUserSettings::Get();
			FLOStyle Next = FLOStyle::Unpack(Saved.Style);
			Edit(Next);
			Saved.Style = Next.Pack();
		};
		// A lime heading over a wrapping grid of tiles.
		auto Grid = [&Root](const FText& Head, TArray<TSharedRef<SWidget>> Tiles)
		{
			Root->AddSlot().AutoHeight().Padding(0, 14, 0, 6)[LOStyle::Section(Head)];
			TSharedRef<SWrapBox> Wrap = SNew(SWrapBox).PreferredSize(560.f).InnerSlotPadding(FVector2D(8.f, 8.f));
			for (const TSharedRef<SWidget>& Tile : Tiles)
			{
				Wrap->AddSlot()[Tile];
			}
			Root->AddSlot().AutoHeight()[Wrap];
		};
		auto Word = [this](const FText& Label, bool bOn, float Size, TFunction<void()> Pick, FName IconName = NAME_None)
		{
			TSharedRef<SVerticalBox> Inside = SNew(SVerticalBox);
			if (!IconName.IsNone())
			{
				Inside->AddSlot().FillHeight(1.f).Padding(Size * 0.2f, Size * 0.12f, Size * 0.2f, 0.f)[SNew(SImage).Image(LOStyle::Icon(IconName)).ColorAndOpacity(FLinearColor(0.75f, 0.76f, 0.78f))];
			}
			Inside->AddSlot().AutoHeight().HAlign(HAlign_Center).VAlign(VAlign_Center).Padding(4.f, IconName.IsNone() ? Size * 0.34f : 2.f, 4.f, 6.f)
				[SNew(STextBlock).Text(Label.ToUpper()).Font(LOStyle::Heading(14)).ColorAndOpacity(FLinearColor(0.92f, 0.92f, 0.9f))];
			return LOStyle::PickTile(Inside, bOn, Size, [this, Pick]() { Pick(); Show(TEXT("Character")); });
		};
		auto Swatch = [this, White](FLinearColor Color, bool bOn, float Size, TFunction<void()> Pick)
		{
			return LOStyle::PickTile(SNew(SBox).Padding(Size * 0.16f)[SNew(SImage).Image(White).ColorAndOpacity(Color.GetClamped(0.f, 1.f).CopyWithNewOpacity(1.f))], bOn, Size,
				[this, Pick]() { Pick(); Show(TEXT("Character")); });
		};
		auto Swatches = [&Swatch](int32 Count, int32 On, TFunction<FLinearColor(int32)> ColorOf, TFunction<void(int32)> Pick, float Gain, float Size)
		{
			TArray<TSharedRef<SWidget>> Tiles;
			for (int32 Index = 0; Index < Count; ++Index)
			{
				Tiles.Add(Swatch(ColorOf(Index) * Gain, On == Index, Size, [Pick, Index]() { Pick(Index); }));
			}
			return Tiles;
		};

		if (Tab == 0)
		{
			Root->AddSlot().AutoHeight().Padding(0, 6, 0, 6)[LOStyle::Section(LOCTEXT("WhoName", "Call sign"))];
			Root->AddSlot().AutoHeight().HAlign(HAlign_Left)
			[
				SNew(SBox).WidthOverride(360.f)
				[SNew(SEditableTextBox).Font(LOStyle::Heading(20)).Text(FText::FromString(User.PlayerName)).HintText(LOCTEXT("NameHint", "Letters, numbers, _")).OnTextChanged_Lambda([](const FText& Text)
				{
					FString Clean;
					for (const TCHAR Letter : Text.ToString().Left(24))
					{
						if (FChar::IsAlnum(Letter) || Letter == TEXT('_')) { Clean.AppendChar(Letter); }
					}
					ULOUserSettings::Get().PlayerName = Clean;
				})]
			];
			Grid(LOCTEXT("BodyHead", "Body"), {
				Word(LOCTEXT("Male", "Male"), User.Body == 0, 96.f, []() { ULOUserSettings::Get().Body = 0; }, "Person"),
				Word(LOCTEXT("Female", "Female"), User.Body == 1, 96.f, []() { ULOUserSettings::Get().Body = 1; }, "Person") });
			Grid(LOCTEXT("SkinTone", "Skin tone"), Swatches(ULOGameSettings::SkinCount, User.Skin, [](int32 I) { return ULOGameSettings::GetSkinColor(I); }, [](int32 I) { ULOUserSettings::Get().Skin = I; }, 1.f, 62.f));
			Grid(LOCTEXT("FaceHead", "Face"), {
				Word(LOCTEXT("Face1", "Face I"), Style.Face == 1, 96.f, [Change]() { Change([](FLOStyle& S) { S.Face = 1; }); }, "Person"),
				Word(LOCTEXT("Face2", "Face II"), Style.Face == 2, 96.f, [Change]() { Change([](FLOStyle& S) { S.Face = 2; }); }, "Person"),
				Word(LOCTEXT("Face3", "Face III"), Style.Face == 3, 96.f, [Change]() { Change([](FLOStyle& S) { S.Face = 3; }); }, "Person") });
			Grid(LOCTEXT("EyesHead", "Eyes"), Swatches(FLOStyle::EyeColors, Style.Eyes - 1, [](int32 I) { return FLOStyle::EyeColorOf(I + 1); }, [Change](int32 I) { Change([I](FLOStyle& S) { S.Eyes = I + 1; }); }, 4.f, 62.f));
		}
		else if (Tab == 1)
		{
			const TArray<FText> Hairs = { LOCTEXT("HairShort", "Short"), LOCTEXT("HairCurls", "Curls"), LOCTEXT("HairBob", "Bob"), LOCTEXT("HairTail", "Tail"), LOCTEXT("HairLong", "Long curls"), LOCTEXT("HairBald", "None"), LOCTEXT("HairPixie", "Pixie") };
			TArray<TSharedRef<SWidget>> Tiles;
			for (int32 Index = 0; Index < Hairs.Num(); ++Index)
			{
				Tiles.Add(Word(Hairs[Index], Style.Hair == Index + 1, 96.f, [Change, Index]() { Change([Index](FLOStyle& S) { S.Hair = Index + 1; }); }));
			}
			Grid(LOCTEXT("HairHead", "Hair"), Tiles);
			Grid(LOCTEXT("HairColHead", "Hair colour"), Swatches(FLOStyle::HairColors, Style.HairColor - 1, [](int32 I) { return FLOStyle::HairColorOf(I + 1); }, [Change](int32 I) { Change([I](FLOStyle& S) { S.HairColor = I + 1; }); }, 3.5f, 62.f));
			if (User.Body == 0)
			{
				const TArray<FText> Beards = { LOCTEXT("BeardNone", "None"), LOCTEXT("BeardLight", "Light"), LOCTEXT("BeardMid", "Medium"), LOCTEXT("BeardHeavy", "Heavy") };
				TArray<TSharedRef<SWidget>> Stubble;
				for (int32 Index = 0; Index < Beards.Num(); ++Index)
				{
					Stubble.Add(Word(Beards[Index], Style.Beard == Index + 1, 96.f, [Change, Index]() { Change([Index](FLOStyle& S) { S.Beard = Index + 1; }); }));
				}
				Grid(LOCTEXT("BeardHead", "Stubble"), Stubble);
			}
		}
		else if (Tab == 2)
		{
			Grid(LOCTEXT("TopHead", "Top"), Swatches(FLOStyle::Tops, (Style.Top > 0 ? Style.Top : FLOStyle::DefaultTop) - 1, [](int32 I) { return FLOStyle::TopColorOf(I + 1); }, [Change](int32 I) { Change([I](FLOStyle& S) { S.Top = I + 1; }); }, 2.5f, 80.f));
			Grid(LOCTEXT("BottomHead", "Trousers"), Swatches(FLOStyle::Bottoms, (Style.Bottom > 0 ? Style.Bottom : FLOStyle::DefaultBottom) - 1, [](int32 I) { return FLOStyle::BottomColorOf(I + 1); }, [Change](int32 I) { Change([I](FLOStyle& S) { S.Bottom = I + 1; }); }, 2.5f, 80.f));
		}
		else if (Tab == 3)
		{
			const TArray<FText> Marks = { LOCTEXT("MarkRaven", "Raven"), LOCTEXT("MarkChain", "Chain"), LOCTEXT("MarkKey", "Key"), LOCTEXT("MarkFlame", "Flame") };
			const FName MarkIcons[] = { "Skull", "Spool", "Key", "Star" };
			TArray<TSharedRef<SWidget>> Tiles;
			for (int32 Index = 0; Index < Marks.Num(); ++Index)
			{
				Tiles.Add(Word(Marks[Index], User.Mark == Index + 1, 110.f, [Index]() { ULOUserSettings::Get().Mark = Index + 1; }, MarkIcons[Index]));
			}
			Grid(LOCTEXT("MarkHead", "Mark"), Tiles);
			Root->AddSlot().AutoHeight().Padding(0, 10, 0, 0)[SNew(SBox).WidthOverride(470.f)[LOStyle::Label(LOCTEXT("MarkHelp", "Inked on the back of your jacket at intake. Your crew will know you by it."), 12, FLinearColor(0.2f, 0.2f, 0.21f))]];
		}
		else
		{
			auto Person = [this]() -> ALOMenuPerson* { return Controller.IsValid() ? Controller->GetStudioPerson() : nullptr; };
			const uint8 On = Person() ? Person()->Sign : 0;
			Grid(LOCTEXT("EmoteHead", "Emotes"), {
				Word(LOCTEXT("TryThumb", "Thumbs up"), On == uint8(ELOGesture::ThumbsUp), 96.f, [Person]() { if (ALOMenuPerson* P = Person()) { P->Sign = P->Sign == uint8(ELOGesture::ThumbsUp) ? 0 : uint8(ELOGesture::ThumbsUp); } }, "Party"),
				Word(LOCTEXT("TryWave", "Wave"), On == uint8(ELOGesture::Wave), 96.f, [Person]() { if (ALOMenuPerson* P = Person()) { P->Sign = P->Sign == uint8(ELOGesture::Wave) ? 0 : uint8(ELOGesture::Wave); } }, "Person"),
				Word(LOCTEXT("TryPoint", "Point"), On == uint8(ELOGesture::Point), 96.f, [Person]() { if (ALOMenuPerson* P = Person()) { P->Sign = P->Sign == uint8(ELOGesture::Point) ? 0 : uint8(ELOGesture::Point); } }, "Target"),
				Word(LOCTEXT("TryStop", "Stop"), On == uint8(ELOGesture::Stop), 96.f, [Person]() { if (ALOMenuPerson* P = Person()) { P->Sign = P->Sign == uint8(ELOGesture::Stop) ? 0 : uint8(ELOGesture::Stop); } }, "Surrender") });
		}

		// Tabs across the top, as in the reference: dark slanted boxes, the open one lime.
		TSharedRef<SHorizontalBox> Tabs = SNew(SHorizontalBox);
		const TArray<FText> TabNames = { LOCTEXT("TabBody", "Body"), LOCTEXT("TabHair", "Hair"), LOCTEXT("TabClothes", "Clothes"), LOCTEXT("TabMark", "Mark"), LOCTEXT("TabEmotes", "Emotes") };
		for (int32 Index = 0; Index < TabNames.Num(); ++Index)
		{
			Tabs->AddSlot().AutoWidth().Padding(0, 0, 6, 0)[SNew(SBox).MinDesiredWidth(118.f)[LOStyle::SlantButton(TabNames[Index], [this, Index]() { ShowTab(Index); }, Tab == Index, 17)]];
		}

		auto Person = [this]() -> ALOMenuPerson* { return Controller.IsValid() ? Controller->GetStudioPerson() : nullptr; };
		const bool bShortName = User.PlayerName.Len() < 3;
		return SNew(SOverlay)
			+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(40, 26, 0, 0)
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight()[SNew(STextBlock).Text(LOCTEXT("CustomTitle", "CHARACTER")).Font(LOStyle::Heading(54)).ColorAndOpacity(FLinearColor(0.98f, 0.98f, 0.97f)).ShadowOffset(FVector2D(2, 2)).ShadowColorAndOpacity(FLinearColor(0, 0, 0, 0.18f))]
				+ SVerticalBox::Slot().AutoHeight().Padding(0, 8, 0, 0)[Tabs]
				+ SVerticalBox::Slot().AutoHeight().Padding(0, 10, 0, 0)[SNew(SBox).WidthOverride(580.f)[Root]]
			]
			// Turn the preview, or roll a random look: small dark buttons under the character.
			+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Bottom).Padding(0, 0, 30, 150)
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth().Padding(0, 0, 6, 0)[LOStyle::SlantButton(LOCTEXT("TurnLeft", "<"), [Person]() { if (ALOMenuPerson* P = Person()) { P->Turn -= 45.f; } }, false, 18)]
				+ SHorizontalBox::Slot().AutoWidth().Padding(0, 0, 6, 0)[LOStyle::SlantButton(LOCTEXT("TurnRight", ">"), [Person]() { if (ALOMenuPerson* P = Person()) { P->Turn += 45.f; } }, false, 18)]
				+ SHorizontalBox::Slot().AutoWidth()[LOStyle::SlantButton(LOCTEXT("Random", "Random"), [this]()
				{
					ULOUserSettings& Saved = ULOUserSettings::Get();
					FLOStyle Rolled;
					Rolled.Face = FMath::RandRange(1, FLOStyle::Faces);
					Rolled.Hair = FMath::RandRange(1, FLOStyle::Hairs);
					Rolled.HairColor = FMath::RandRange(1, FLOStyle::HairColors);
					Rolled.Eyes = FMath::RandRange(1, FLOStyle::EyeColors);
					Rolled.Beard = FMath::RandRange(1, FLOStyle::Beards);
					Rolled.Top = FMath::RandRange(1, FLOStyle::Tops);
					Rolled.Bottom = FMath::RandRange(1, FLOStyle::Bottoms);
					Saved.Style = Rolled.Pack();
					Saved.Skin = FMath::RandRange(0, ULOGameSettings::SkinCount - 1);
					Show(TEXT("Character"));
				}, false, 18)]
			]
			// Save / begin intake: the big lime button, bottom right above the strip.
			+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Bottom).Padding(0, 0, 30, 56)
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Right).Padding(0, 0, 0, 6)
				[SNew(STextBlock).Visibility(bShortName ? EVisibility::Visible : EVisibility::Collapsed).Text(LOCTEXT("NameShort", "YOUR CALL SIGN NEEDS 3 OR MORE LETTERS")).Font(LOStyle::Heading(14)).ColorAndOpacity(LOStyle::Danger)]
				+ SVerticalBox::Slot().AutoHeight()
				[
					SNew(SBox).WidthOverride(330.f).HeightOverride(70.f)
					[
						SNew(SButton).IsFocusable(false).ButtonStyle(&LOStyle::FlatStyle()).ButtonColorAndOpacity(LOStyle::Accent).HAlign(HAlign_Right).VAlign(VAlign_Center).ContentPadding(FMargin(0, 0, 24, 0))
						.OnClicked_Lambda([this]()
						{
							ULOUserSettings& Saved = ULOUserSettings::Get();
							if (Saved.PlayerName.Len() < 3)
							{
								Show(TEXT("Character"));
								return FReply::Handled();
							}
							Saved.SaveSettings();
							if (Saved.bCharacterMade) { Show(TEXT("Servers")); }
							else { Controller->StartOpening(); }
							return FReply::Handled();
						})
						[SNew(STextBlock).Text(User.bCharacterMade ? LOCTEXT("SaveLook", "SAVE") : LOCTEXT("IntoYard", "BEGIN INTAKE")).Font(LOStyle::Heading(36)).ColorAndOpacity(LOStyle::AccentText)]
					]
				]
			]
			+ SOverlay::Slot().VAlign(VAlign_Bottom)[Footer()];
	}

	// ---------------------------------------------------------------- Servers and settings (the cell)

	void BuildServers(TSharedRef<SVerticalBox> Root)
	{
		const ULOUserSettings& User = ULOUserSettings::Get();
		Root->AddSlot().AutoHeight()[LOStyle::PageTitle(LOCTEXT("ServerTitle", "Choose a server"), LOCTEXT("ServerKick", "Deployment"))];
		Root->AddSlot().AutoHeight().Padding(0, 8, 0, 18)[LOStyle::Label(LOCTEXT("ServerHelp", "Your home, base and neighbours live on one server. The city is filled from the whole region."), 12, LOStyle::Dim)];
		const TArray<FLOServerEntry>& Servers = ULOGameSettings::Get().Servers;
		for (int32 Index = 0; Index < Servers.Num(); ++Index)
		{
			const bool bHome = Servers[Index].Id == User.LastServer;
			Root->AddSlot().AutoHeight().Padding(0, 4)
			[
				SNew(SButton).IsFocusable(false).ButtonStyle(&LOStyle::FlatStyle()).ContentPadding(FMargin(16, 10)).ButtonColorAndOpacity(bHome ? FLinearColor(0.07f, 0.09f, 0.02f, 0.94f) : FLinearColor(0.03f, 0.032f, 0.035f, 0.9f))
				.OnClicked_Lambda([this, Index]() { Controller->JoinServer(Index); return FReply::Handled(); })
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, 14, 0)[SNew(SBox).WidthOverride(28.f).HeightOverride(28.f)[SNew(SImage).Image(LOStyle::Icon(bHome ? "House" : "Pin")).ColorAndOpacity(LOStyle::Accent)]]
					+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
					[
						SNew(SVerticalBox)
						+ SVerticalBox::Slot().AutoHeight()[SNew(STextBlock).Text(Servers[Index].DisplayName.ToUpper()).Font(LOStyle::Heading(22)).ColorAndOpacity(LOStyle::Text)]
						+ SVerticalBox::Slot().AutoHeight()[SNew(STextBlock).Text(bHome ? FText::Format(LOCTEXT("ServerHome", "{0}  //  YOUR SERVER"), FText::FromString(Servers[Index].Region)) : FText::FromString(Servers[Index].Region)).Font(LOStyle::Heading(12)).ColorAndOpacity(bHome ? LOStyle::Accent : LOStyle::Dim)]
					]
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[SNew(STextBlock).Text(LOCTEXT("JoinTag", "JOIN")).Font(LOStyle::Heading(18)).ColorAndOpacity(LOStyle::Accent)]
				]
			];
		}
	}

	/** Real engine settings: quality, window, frame cap, vsync. Saved to GameUserSettings.ini. */
	void BuildSettings(TSharedRef<SVerticalBox> Root)
	{
		Root->AddSlot().AutoHeight().Padding(0, 0, 0, 16)[LOStyle::PageTitle(LOCTEXT("SetTitle", "Settings"), LOCTEXT("SetKick", "Graphics and display"))];
		LOSettingsPanel::Build(Root, SettingsTab, [this]() { Show(TEXT("Settings")); });
		Root->AddSlot().AutoHeight().Padding(0, 10, 0, 0)[LOStyle::Label(LOCTEXT("SetMore", "Sound, controls and social settings are in game: press O."), 11, LOStyle::Dim)];
	}

	FName Current;
	int32 SettingsTab = 0;
	int32 Tab = 0;

	TWeakObjectPtr<ALOFrontEndController> Controller;
};

// ---------------------------------------------------------------- Front end

ALOMenuPerson::ALOMenuPerson()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	Person = CreateDefaultSubobject<ULOBodyComponent>(TEXT("Person"));
	Person->SetupAttachment(RootComponent);
}

void ALOMenuPerson::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const ULOUserSettings& User = ULOUserSettings::Get();
	FLOOutfit Outfit;
	Outfit.bFemale = User.Body == 1;
	Outfit.Skin = ULOGameSettings::GetSkinColor(User.Skin);
	// Teal top and charcoal trousers unless other colours were picked. The cell's person wears the intake whites and
	// orange shorts, whatever was picked.
	const FLOStyle Style = FLOStyle::Unpack(User.Style);
	Outfit.Style = User.Style;
	Outfit.Shirt = bIntake ? FLOStyle::TopColorOf(FLOStyle::IntakeTop) : Style.Top > 0 ? FLOStyle::TopColorOf(Style.Top) : FLOStyle::TopColorOf(FLOStyle::DefaultTop);
	Outfit.Trousers = bIntake ? FLOStyle::BottomColorOf(FLOStyle::IntakeBottom) : Style.Bottom > 0 ? FLOStyle::BottomColorOf(Style.Bottom) : FLOStyle::BottomColorOf(FLOStyle::DefaultBottom);
	Outfit.Mark = User.Mark;
	Outfit.Pack = bIntake ? NAME_None : FName(TEXT("SM_LO_Pack"));
	Person->Dress(Outfit);
	// The character page can turn the preview; it eases to the asked angle.
	Turned = FMath::FInterpTo(Turned, Turn, DeltaSeconds, 6.f);
	Person->SetRelativeRotation(FRotator(0, -90.f + Turned, 0));
	FLOPose Pose;
	Pose.Gesture = Sign;
	Pose.bSeated = bSeated;
	Person->SetPose(Pose);
}

ALOFrontEndMode::ALOFrontEndMode()
{
	PlayerControllerClass = ALOFrontEndController::StaticClass();
	DefaultPawnClass = nullptr;
	HUDClass = nullptr;
}

void ALOFrontEndController::BeginPlay()
{
	Super::BeginPlay();
	BuildSets();
	ShowScene(false);
	if (UGameViewportClient* Viewport = IsLocalController() ? GetWorld()->GetGameViewport() : nullptr)
	{
		FString First;
		const UWorld* World = GetWorld();
		First = World->URL.GetOption(TEXT("Page="), TEXT(""));
		Page = SNew(SLOFrontEnd).Controller(this).First(FName(*First));
		Viewport->AddViewportWidgetContent(Page.ToSharedRef(), 10);
		SetShowMouseCursor(true);
		FInputModeUIOnly Mode;
		Mode.SetWidgetToFocus(Page);
		SetInputMode(Mode);
	}
	AutoNext = GetWorld()->GetTimeSeconds() + 1.5;
}

// ---------------------------------------------------------------- Menu sets

namespace
{
	/** The sets stand far below the map, each closed in on all sides so no daylight gets in. */
	const FVector CellAt(0.0, 0.0, -30000.0);
	const FVector StudioAt(0.0, 8000.0, -30000.0);

	UMaterialInterface* SetMaterial(const TCHAR* Name)
	{
		return LoadObject<UMaterialInterface>(nullptr, *FString::Printf(TEXT("/Game/LastOut/Materials/%s.%s"), Name, Name), nullptr, LOAD_NoWarn | LOAD_Quiet);
	}

	AStaticMeshActor* SetPiece(UWorld* World, const TCHAR* MeshPath, const FVector& At, const FRotator& Turn, const FVector& Scale, const TCHAR* Material = nullptr)
	{
		UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, MeshPath, nullptr, LOAD_NoWarn | LOAD_Quiet);
		if (!Mesh)
		{
			return nullptr;
		}
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		AStaticMeshActor* Piece = World->SpawnActor<AStaticMeshActor>(At, Turn, Params);
		Piece->GetStaticMeshComponent()->SetMobility(EComponentMobility::Movable);
		Piece->GetStaticMeshComponent()->SetStaticMesh(Mesh);
		Piece->SetActorScale3D(Scale);
		Piece->GetStaticMeshComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		if (Material)
		{
			if (UMaterialInterface* Found = SetMaterial(Material))
			{
				for (int32 Index = 0; Index < Piece->GetStaticMeshComponent()->GetNumMaterials(); ++Index)
				{
					Piece->GetStaticMeshComponent()->SetMaterial(Index, Found);
				}
			}
		}
		return Piece;
	}

	/** A box from Min to Max (cm), in a world-fixed material. */
	AStaticMeshActor* Block(UWorld* World, const FVector& Min, const FVector& Max, const TCHAR* Material)
	{
		return SetPiece(World, TEXT("/Engine/BasicShapes/Cube.Cube"), (Min + Max) * 0.5, FRotator::ZeroRotator, (Max - Min) / 100.0, Material);
	}

	/** Makes a drawn-surface block one flat colour: no detail texture, no bumps (the studio's seamless grey). */
	void Plain(AStaticMeshActor* Piece, const FLinearColor& Color)
	{
		UStaticMeshComponent* Mesh = Piece ? Piece->GetStaticMeshComponent() : nullptr;
		UMaterialInstanceDynamic* Flat = Mesh ? Mesh->CreateDynamicMaterialInstance(0) : nullptr;
		if (!Flat)
		{
			return;
		}
		Flat->SetVectorParameterValue(TEXT("Color"), Color);
		Flat->SetVectorParameterValue(TEXT("Second"), Color);
		Flat->SetScalarParameterValue(TEXT("Tile"), 100000.f);
		Flat->SetScalarParameterValue(TEXT("Bump"), 0.f);
		Flat->SetScalarParameterValue(TEXT("Roughness"), 0.95f);
	}

	/** Six sides of a room around a set (the camera side too, so the box is closed). Returns the pieces. */
	TArray<AStaticMeshActor*> Room(UWorld* World, const FVector& Min, const FVector& Max, const TCHAR* Walls, const TCHAR* Floor)
	{
		const double T = 40.0;
		return {
			Block(World, FVector(Min.X - T, Min.Y - T, Min.Z - T), FVector(Max.X + T, Max.Y + T, Min.Z), Floor),
			Block(World, FVector(Min.X - T, Min.Y - T, Max.Z), FVector(Max.X + T, Max.Y + T, Max.Z + T), Walls),
			Block(World, FVector(Min.X - T, Min.Y - T, Min.Z), FVector(Min.X, Max.Y + T, Max.Z), Walls),
			Block(World, FVector(Max.X, Min.Y - T, Min.Z), FVector(Max.X + T, Max.Y + T, Max.Z), Walls),
			Block(World, FVector(Min.X, Min.Y - T, Min.Z), FVector(Max.X, Min.Y, Max.Z), Walls),
			Block(World, FVector(Min.X, Max.Y, Min.Z), FVector(Max.X, Max.Y + T, Max.Z), Walls) };
	}

	void PointLamp(UWorld* World, const FVector& At, const FLinearColor& Color, float Candelas, float Radius, bool bShadows = true)
	{
		APointLight* Lamp = World->SpawnActor<APointLight>(At, FRotator::ZeroRotator);
		UPointLightComponent* Light = Lamp->PointLightComponent;
		Light->SetMobility(EComponentMobility::Movable);
		Light->SetIntensityUnits(ELightUnits::Candelas);
		Light->SetIntensity(Candelas);
		Light->SetLightColor(Color);
		Light->SetAttenuationRadius(Radius);
		Light->SetSourceRadius(20.f);
		Light->SetCastShadows(bShadows);
	}

	void SpotLamp(UWorld* World, const FVector& At, const FVector& Target, const FLinearColor& Color, float Candelas, float Cone, float Soft)
	{
		ASpotLight* Lamp = World->SpawnActor<ASpotLight>(At, (Target - At).Rotation());
		USpotLightComponent* Light = Lamp->SpotLightComponent;
		Light->SetMobility(EComponentMobility::Movable);
		Light->SetIntensityUnits(ELightUnits::Candelas);
		Light->SetIntensity(Candelas);
		Light->SetLightColor(Color);
		Light->SetAttenuationRadius((Target - At).Size() * 2.5f);
		Light->SetOuterConeAngle(Cone);
		Light->SetInnerConeAngle(Cone * 0.5f);
		Light->SetSourceRadius(Soft);
		Light->SetSoftSourceRadius(Soft);
	}

	ACameraActor* SetCamera(UWorld* World, const FVector& At, const FRotator& Look, float Fov, float Exposure)
	{
		ACameraActor* Camera = World->SpawnActor<ACameraActor>(At, Look);
		UCameraComponent* Lens = Camera->GetCameraComponent();
		Lens->SetFieldOfView(Fov);
		Lens->SetConstraintAspectRatio(false);
		// Fixed exposure: the sets are lit for it, and nothing outside changes it.
		FPostProcessSettings& Post = Lens->PostProcessSettings;
		Post.bOverride_AutoExposureMethod = true;
		Post.AutoExposureMethod = AEM_Manual;
		Post.bOverride_AutoExposureApplyPhysicalCameraExposure = true;
		Post.AutoExposureApplyPhysicalCameraExposure = false;
		Post.bOverride_AutoExposureBias = true;
		Post.AutoExposureBias = Exposure;
		Lens->PostProcessBlendWeight = 1.f;
		return Camera;
	}
}

void ALOFrontEndController::BuildSets()
{
	UWorld* World = GetWorld();
	const FRotator Face(0.0, 180.0, 0.0);

	// The holding cell (title, servers, settings): bare concrete, bars on the left with a corridor behind lit red,
	// a steel bunk on the right, a cold shaft of window light across it. Camera looks along +X.
	{
		const FVector O = CellAt;
		Room(World, O + FVector(-420, -400, 0), O + FVector(740, 400, 340), TEXT("MI_LO_Concrete"), TEXT("MI_LO_Concrete"));
		// Back wall with the bar gap on the left.
		Block(World, O + FVector(300, -50, 0), O + FVector(340, 400, 340), TEXT("MI_LO_Concrete"));
		Block(World, O + FVector(300, -400, 0), O + FVector(340, -350, 340), TEXT("MI_LO_Concrete"));
		Block(World, O + FVector(300, -350, 280), O + FVector(340, -50, 340), TEXT("MI_LO_Concrete"));
		SetPiece(World, TEXT("/Game/LastOut/Meshes/SM_LO_Bars.SM_LO_Bars"), O + FVector(320, -200, 0), FRotator::ZeroRotator, FVector(1.0));
		// A dark painted band along the foot of the walls.
		Block(World, O + FVector(296, -50, 0), O + FVector(300, 400, 110), TEXT("MI_LO_Char"));
		// The bunk: a steel slab on two brackets, a folded blanket at one end.
		Block(World, O + FVector(205, -40, 40), O + FVector(296, 200, 48), TEXT("MI_LO_Steel"));
		Block(World, O + FVector(270, -30, 0), O + FVector(290, -20, 40), TEXT("MI_LO_Steel"));
		Block(World, O + FVector(270, 180, 0), O + FVector(290, 190, 40), TEXT("MI_LO_Steel"));
		Block(World, O + FVector(212, 130, 48), O + FVector(290, 195, 62), TEXT("MI_LO_Fabric"));
		// Light: the window shaft, a dim ceiling lamp, the corridor's red glow and a faint fill from the camera side.
		SpotLamp(World, O + FVector(60, 380, 330), O + FVector(220, 40, 30), FLinearColor(0.85f, 0.9f, 1.f), 900.f, 26.f, 8.f);
		PointLamp(World, O + FVector(60, 0, 320), FLinearColor(1.f, 0.85f, 0.7f), 25.f, 900.f);
		PointLamp(World, O + FVector(560, -220, 250), FLinearColor(1.f, 0.12f, 0.06f), 6.f, 700.f);
		PointLamp(World, O + FVector(-300, 0, 180), FLinearColor(0.8f, 0.85f, 1.f), 15.f, 1000.f, false);

		ALOMenuPerson* Seated = World->SpawnActor<ALOMenuPerson>(O + FVector(250.f, 30, -45.f), Face);
		if (Seated)
		{
			Seated->bSeated = true;
			Seated->bIntake = true;
		}
		CellCamera = SetCamera(World, O + FVector(-180, 0, 125), FRotator(-6.0, 0.0, 0.0), 60.f, 0.f);
	}

	// The photo studio (character page): soft grey all round, a pool of light on the floor, the person standing right
	// of centre and facing the camera.
	{
		const FVector O = StudioAt;
		const float Grey = 0.3f;
		for (AStaticMeshActor* Side : Room(World, O + FVector(-800, -900, 0), O + FVector(900, 900, 700), TEXT("MI_LO_CleanWhite"), TEXT("MI_LO_CleanWhite")))
		{
			Plain(Side, FLinearColor(Grey, Grey * 1.01f, Grey * 1.03f));
		}
		SpotLamp(World, O + FVector(-260, -260, 360), O + FVector(0, 0, 110), FLinearColor(1.f, 0.98f, 0.95f), 500.f, 35.f, 40.f);
		SpotLamp(World, O + FVector(0, 0, 650), O + FVector(0, 0, 0), FLinearColor(1.f, 1.f, 1.f), 900.f, 40.f, 60.f);
		PointLamp(World, O + FVector(-250, 220, 180), FLinearColor(0.95f, 0.97f, 1.f), 60.f, 1500.f, false);
		PointLamp(World, O + FVector(450, 0, 400), FLinearColor(1.f, 1.f, 1.f), 150.f, 2500.f, false);

		StudioPerson = World->SpawnActor<ALOMenuPerson>(O, FRotator(0.0, 190.0, 0.0));
		StudioCamera = SetCamera(World, O + FVector(-360, -100, 95), FRotator(-2.0, 0.0, 0.0), 60.f, 0.f);
	}
}

void ALOFrontEndController::ShowScene(bool bStudio)
{
	if (AActor* Camera = bStudio ? StudioCamera.Get() : CellCamera.Get())
	{
		SetViewTarget(Camera);
	}
}

void ALOFrontEndController::EndPlay(const EEndPlayReason::Type Reason)
{
	if (UGameViewportClient* Viewport = Page.IsValid() ? GetWorld()->GetGameViewport() : nullptr)
	{
		Viewport->RemoveViewportWidgetContent(Page.ToSharedRef());
	}
	Page.Reset();
	Super::EndPlay(Reason);
}

void ALOFrontEndController::PlayerTick(float DeltaTime)
{
	Super::PlayerTick(DeltaTime);
	if (!IsAutoTest() || !Page.IsValid() || GetWorld()->GetTimeSeconds() < AutoNext)
	{
		return;
	}
	AutoNext = GetWorld()->GetTimeSeconds() + 1.5;
	ULOUserSettings& User = ULOUserSettings::Get();
	// The page is asked for by the opening when it ends.
	const bool bServers = FName(GetWorld()->URL.GetOption(TEXT("Page="), TEXT(""))) == TEXT("Servers");
	ConsoleCommand(TEXT("shot showui"));
	if (bServers)
	{
		UE_LOG(LogLastOut, Display, TEXT("FRONT servers made=%d mark=%d"), User.bCharacterMade, User.Mark);
		if (AutoStep++ > 0)
		{
			JoinServer(0);
		}
		return;
	}
	if (AutoStep == 0)
	{
		UE_LOG(LogLastOut, Display, TEXT("FRONT title"));
		Page->Show(TEXT("Character"));
	}
	else if (AutoStep == 1)
	{
		FParse::Value(FCommandLine::Get(), TEXT("LOPlayer="), User.PlayerName);
		User.Body = 1;
		User.Skin = 3;
		User.bCharacterMade = false;
		Page->Show(TEXT("Character"));
		UE_LOG(LogLastOut, Display, TEXT("FRONT character body=%d skin=%d"), User.Body, User.Skin);
	}
	else
	{
		StartOpening();
	}
	++AutoStep;
}

void ALOFrontEndController::StartOpening()
{
	UGameplayStatics::OpenLevel(this, OpeningMap);
}

void ALOFrontEndController::JoinServer(int32 Index)
{
	const TArray<FLOServerEntry>& Servers = ULOGameSettings::Get().Servers;
	ULOUserSettings& User = ULOUserSettings::Get();
	if (!Servers.IsValidIndex(Index))
	{
		return;
	}
	User.LastServer = Servers[Index].Id;
	User.SaveSettings();
	FString State = Servers[Index].State;
	FParse::Value(FCommandLine::Get(), *FString::Printf(TEXT("LOJoinState_%s="), *Servers[Index].Id.ToString()), State);
	if (!State.IsEmpty())
	{
		if (!bJoining)
		{
			bJoining = true;
			JoinViaState(Index, 0);
		}
		return;
	}
	UE_LOG(LogLastOut, Display, TEXT("FRONT join %s at %s"), *Servers[Index].Id.ToString(), *Servers[Index].Address);
	TravelToServer(Servers[Index].Address);
}

void ALOFrontEndController::TravelToServer(const FString& Address)
{
	const ULOUserSettings& User = ULOUserSettings::Get();
	FString Key = User.PlayerName;
	FParse::Value(FCommandLine::Get(), TEXT("LOPlayer="), Key);
	// TEST IDENTITY, see ALOGameMode::ResolvePlayerKey.
	const FString Tattoo = User.IntakeTattoo.IsNone() ? FString() : FString::Printf(TEXT("?Tattoo=%s"), *User.IntakeTattoo.ToString());
	ClientTravel(FString::Printf(TEXT("%s?PlayerKey=%s?Body=%d?Skin=%d?Mark=%d?Style=%d%s"), *Address, *Key, User.Body, User.Skin, User.Mark, User.Style, *Tattoo), TRAVEL_Absolute);
}

void ALOFrontEndController::JoinViaState(int32 Index, int32 Attempt)
{
	const FLOServerEntry& Server = ULOGameSettings::Get().Servers[Index];
	FString State = Server.State;
	FParse::Value(FCommandLine::Get(), *FString::Printf(TEXT("LOJoinState_%s="), *Server.Id.ToString()), State);
	FString Key = ULOUserSettings::Get().PlayerName;
	FParse::Value(FCommandLine::Get(), TEXT("LOPlayer="), Key);
	const TSharedRef<FJsonObject> Body = MakeShared<FJsonObject>();
	Body->SetStringField(TEXT("key"), Key);
	Body->SetStringField(TEXT("location"), TEXT("RavensGate"));  // new players start in the main map's safe area
	UE_LOG(LogLastOut, Display, TEXT("FRONT join %s via State %s (try %d)"), *Server.Id.ToString(), *State, Attempt + 1);
	LOState::CallAsync(State, TEXT("/travel"), Body, [WeakThis = TWeakObjectPtr<ALOFrontEndController>(this), Index, Attempt](TSharedPtr<FJsonObject> Reply)
	{
		ALOFrontEndController* This = WeakThis.Get();
		if (!This)
		{
			return;
		}
		bool bOk = false;
		bool bStarting = false;
		FString Address, Error;
		if (Reply.IsValid())
		{
			Reply->TryGetBoolField(TEXT("ok"), bOk);
			Reply->TryGetBoolField(TEXT("starting"), bStarting);
			Reply->TryGetStringField(TEXT("address"), Address);
			Reply->TryGetStringField(TEXT("error"), Error);
		}
		if (bOk && !Address.IsEmpty())
		{
			UE_LOG(LogLastOut, Display, TEXT("FRONT join -> %s"), *Address);
			This->bJoining = false;
			This->TravelToServer(Address);
			return;
		}
		// The State may itself still be starting, or opening a copy: keep asking for about two minutes.
		if (Attempt < 60)
		{
			FTimerHandle Retry;
			This->GetWorldTimerManager().SetTimer(Retry, FTimerDelegate::CreateWeakLambda(This, [This, Index, Attempt]() { This->JoinViaState(Index, Attempt + 1); }), 2.f, false);
			return;
		}
		This->bJoining = false;
		UE_LOG(LogLastOut, Warning, TEXT("FRONT join failed: %s"), Error.IsEmpty() ? TEXT("State unreachable") : *Error);
		This->ClientMessage(Error.IsEmpty() ? TEXT("The server is not answering. Try again shortly.") : Error);
	});
}

// ---------------------------------------------------------------- Opening: things to use

ALOOpeningPoint::ALOOpeningPoint()
{
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	RootComponent = Mesh;
	Mesh->SetStaticMesh(Cube.Object);
	Sign = CreateDefaultSubobject<UTextRenderComponent>(TEXT("Sign"));
	Sign->SetupAttachment(Mesh);
	Sign->SetUsingAbsoluteScale(true);
	Sign->SetHorizontalAlignment(EHTA_Center);
	Sign->SetWorldSize(22.f);
	Sign->SetRelativeLocation(FVector(60.f, 0, 70.f));
	Light = CreateDefaultSubobject<UPointLightComponent>(TEXT("Light"));
	Light->SetupAttachment(Mesh);
	Light->SetUsingAbsoluteScale(true);
	Light->SetRelativeLocation(FVector(80.f, 0, 120.f));
	Light->SetIntensityUnits(ELightUnits::Candelas);
	Light->SetAttenuationRadius(600.f);
	Light->SetCastShadows(false);
	Light->SetLightColor(FLinearColor(1.f, 0.6f, 0.25f));
	Light->SetIntensity(0.f);
}

void ALOOpeningPoint::SetActive(bool bActive) { Light->SetIntensity(bActive ? 22.f : 0.f); }

ALOOpeningPawn::ALOOpeningPawn()
{
	bUseControllerRotationYaw = true;
	GetCapsuleComponent()->InitCapsuleSize(36.f, 92.f);
	GetCharacterMovement()->MaxWalkSpeed = 380.f;
	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(RootComponent);
	Camera->SetRelativeLocation(FVector(10.f, 0, 68.f));
	Camera->bUsePawnControlRotation = true;
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cylinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	Bar = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Bar"));
	Bar->SetupAttachment(Camera);
	Bar->SetStaticMesh(Cylinder.Object);
	Bar->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Bar->SetRelativeScale3D(FVector(0.035f, 0.035f, 0.7f));
	Bar->SetRelativeLocation(FVector(55.f, 24.f, -22.f));
	Bar->SetVisibility(false);
}

ALOOpeningMode::ALOOpeningMode()
{
	PlayerControllerClass = ALOOpeningController::StaticClass();
	DefaultPawnClass = ALOOpeningPawn::StaticClass();
	HUDClass = ALOOpeningHUD::StaticClass();
}

// ---------------------------------------------------------------- Opening: play

void ALOOpeningController::BeginPlay()
{
	Super::BeginPlay();
	SetShowMouseCursor(false);
	SetInputMode(FInputModeGameOnly());
	if (ALOOpeningPoint* First = FindPoint(Step))
	{
		First->SetActive(true);
	}
	AutoNext = GetWorld()->GetTimeSeconds() + 2.0;
}

ALOOpeningPoint* ALOOpeningController::FindPoint(ELOOpeningStep For) const
{
	for (TActorIterator<ALOOpeningPoint> It(GetWorld()); It; ++It)
	{
		if (It->Step == For)
		{
			return *It;
		}
	}
	return nullptr;
}

bool ALOOpeningController::IsNear(const ALOOpeningPoint* Point) const
{
	return Point && GetPawn() && FVector::Dist2D(Point->GetActorLocation(), GetPawn()->GetActorLocation()) < 260.0;
}

FText ALOOpeningController::GetObjective() const
{
	switch (Step)
	{
	case ELOOpeningStep::IntakeTag: return LOCTEXT("OpTag", "Holding yard. A tag, a number, a bunk.");
	case ELOOpeningStep::InkMark: return LOCTEXT("OpInk", "Everyone inside wears a mark. Yours comes later.");
	case ELOOpeningStep::PryBar: return LOCTEXT("OpBar", "Guards at the gate. A pry bar in the tool crate.");
	case ELOOpeningStep::BreakWall: return LOCTEXT("OpWall", "The back wall is rotten through.");
	case ELOOpeningStep::CableCar: return LOCTEXT("OpCar", "The cable car. Down to the safe area, and out.");
	default: return FText::GetEmpty();
	}
}

FText ALOOpeningController::GetPrompt() const
{
	if (bChoosingTattoo)
	{
		return LOCTEXT("OpTattoo", "Pick your tattoo. It becomes the patch you wear.   [1-4] or click");
	}
	return Step == ELOOpeningStep::Done ? FText::GetEmpty() : LOCTEXT("OpSkip", "[Space] Skip");
}

// The intake tattoos come from LOBoard::IntakeTattoos() (the server gives the same ids); names and lines live here.
struct FLOIntakeTattoo { const TCHAR* Id; FText Name; FText Line; };
static const FLOIntakeTattoo* FindTattooWords(FName Id)
{
	static const TArray<FLOIntakeTattoo> Words = {
		{ TEXT("PatchRaven"), LOCTEXT("TatRaven", "RAVEN"), LOCTEXT("TatRavenL", "Watches the gate.") },
		{ TEXT("PatchKey"), LOCTEXT("TatKey", "KEY"), LOCTEXT("TatKeyL", "Every lock opens.") },
		{ TEXT("PatchCompass"), LOCTEXT("TatCompass", "COMPASS"), LOCTEXT("TatCompassL", "Always finds the way out.") },
		{ TEXT("PatchSerpent"), LOCTEXT("TatSerpent", "SERPENT"), LOCTEXT("TatSerpentL", "Slips through the wire.") },
	};
	return Words.FindByPredicate([Id](const FLOIntakeTattoo& W) { return Id == W.Id; });
}

int32 ALOOpeningController::NumTattoos() { return LOBoard::IntakeTattoos().Num(); }
FName ALOOpeningController::GetTattooId(int32 Index) { return LOBoard::IntakeTattoos().IsValidIndex(Index) ? LOBoard::IntakeTattoos()[Index] : NAME_None; }
FText ALOOpeningController::GetTattooName(int32 Index)
{
	const FLOIntakeTattoo* W = FindTattooWords(GetTattooId(Index));
	return W ? W->Name : FText::FromString(GetTattooId(Index).ToString().Replace(TEXT("Patch"), TEXT("")).ToUpper());
}
FText ALOOpeningController::GetTattooLine(int32 Index)
{
	const FLOIntakeTattoo* W = FindTattooWords(GetTattooId(Index));
	return W ? W->Line : FText::GetEmpty();
}

FVector4f ALOOpeningController::GetTattooCard(int32 Index, float ScreenW, float ScreenH)
{
	const float U = FMath::Max(0.6f, ScreenH / 1080.f);
	const float CardW = 260.f * U, CardH = 300.f * U, Gap = 28.f * U;
	const float Row = NumTattoos() * CardW + (NumTattoos() - 1) * Gap;
	return FVector4f((ScreenW - Row) * 0.5f + Index * (CardW + Gap), ScreenH * 0.5f - CardH * 0.5f, CardW, CardH);
}

int32 ALOOpeningController::GetHoveredTattoo() const
{
	float X = 0.f, Y = 0.f;
	int32 W = 0, H = 0;
	GetViewportSize(W, H);
	if (!bChoosingTattoo || !GetMousePosition(X, Y))
	{
		return INDEX_NONE;
	}
	for (int32 Index = 0; Index < NumTattoos(); ++Index)
	{
		const FVector4f Card = GetTattooCard(Index, W, H);
		if (X >= Card.X && X <= Card.X + Card.Z && Y >= Card.Y && Y <= Card.Y + Card.W)
		{
			return Index;
		}
	}
	return INDEX_NONE;
}

void ALOOpeningController::PlayerTick(float DeltaTime)
{
	Super::PlayerTick(DeltaTime);
	ALOOpeningPawn* Me = GetPawn<ALOOpeningPawn>();
	if (!Me)
	{
		return;
	}
	Swing = FMath::Max(0.f, Swing - DeltaTime * 4.f);
	Me->Bar->SetRelativeRotation(FRotator(-25.f - 70.f * Swing, 0, 15.f));

	if (bChoosingTattoo)
	{
		const FKey Choices[] = { EKeys::One, EKeys::Two, EKeys::Three, EKeys::Four };
		for (int32 Index = 0; Index < NumTattoos() && Index < 4; ++Index)
		{
			if (WasInputKeyJustPressed(Choices[Index]))
			{
				PickTattoo(Index);
				return;
			}
		}
		if (WasInputKeyJustPressed(EKeys::LeftMouseButton) && GetHoveredTattoo() != INDEX_NONE)
		{
			PickTattoo(GetHoveredTattoo());
			return;
		}
		if (IsAutoTest() && GetWorld()->GetTimeSeconds() > AutoNext)
		{
			ConsoleCommand(TEXT("shot showui"));
			PickTattoo(1);
		}
		return;
	}
	if (Step == ELOOpeningStep::Done)
	{
		return;
	}
	// The cutscene: no walking; Space skips straight to the tattoo.
	if (WasInputKeyJustPressed(EKeys::SpaceBar) || WasInputKeyJustPressed(EKeys::Escape))
	{
		if (ALOOpeningPoint* Old = FindPoint(Step))
		{
			Old->SetActive(false);
		}
		Step = ELOOpeningStep::Done;
		StartTattooChoice();
		return;
	}
	if (GetWorld()->GetTimeSeconds() > AutoNext)
	{
		PlayBeat();
	}
}

void ALOOpeningController::PlayBeat()
{
	ALOOpeningPawn* Me = GetPawn<ALOOpeningPawn>();
	const ALOOpeningPoint* Point = FindPoint(Step);
	const bool bWall = Step == ELOOpeningStep::BreakWall;
	// One beat per step (a few quick blows for the wall), slower when someone is watching than in tests.
	AutoNext = GetWorld()->GetTimeSeconds() + (bWall && HitsDone > 0 ? 0.6 : IsAutoTest() ? 1.2 : 3.0);
	if (IsAutoTest())
	{
		ConsoleCommand(TEXT("shot showui"));
	}
	if (Me && Point)
	{
		Me->SetActorLocation(Point->GetActorLocation() + Point->GetActorForwardVector() * 170.0 + FVector(0, 0, 40.0), false, nullptr, ETeleportType::TeleportPhysics);
		SetControlRotation((Point->GetActorLocation() - Me->GetActorLocation()).Rotation());
	}
	Use();
}

void ALOOpeningController::Use()
{
	ALOOpeningPoint* Point = FindPoint(Step);
	if (!IsNear(Point))
	{
		return;
	}
	if (Step == ELOOpeningStep::BreakWall)
	{
		Swing = 1.f;
		// Every hit knocks the panel back a little. The last one brings it down.
		Point->AddActorWorldRotation(FRotator(0, 0, 2.5f));
		if (++HitsDone < Point->Hits)
		{
			return;
		}
		Point->SetActorHiddenInGame(true);
		Point->SetActorEnableCollision(false);
	}
	if (Step == ELOOpeningStep::PryBar)
	{
		GetPawn<ALOOpeningPawn>()->Bar->SetVisibility(true);
		Point->SetActorHiddenInGame(true);
	}
	Advance();
}

void ALOOpeningController::StartTattooChoice()
{
	bChoosingTattoo = true;
	AutoNext = GetWorld()->GetTimeSeconds() + 1.2;
	SetShowMouseCursor(true);
	SetInputMode(FInputModeGameAndUI());
}

void ALOOpeningController::PickTattoo(int32 Index)
{
	ULOUserSettings::Get().IntakeTattoo = GetTattooId(Index);
	UE_LOG(LogLastOut, Display, TEXT("OPENING tattoo %s"), *GetTattooId(Index).ToString());
	bChoosingTattoo = false;
	Leave();
}

void ALOOpeningController::Advance()
{
	if (ALOOpeningPoint* Old = FindPoint(Step))
	{
		Old->SetActive(false);
	}
	UE_LOG(LogLastOut, Display, TEXT("OPENING step %d done"), int32(Step));
	Step = ELOOpeningStep(uint8(Step) + 1);
	if (ALOOpeningPoint* Next = FindPoint(Step))
	{
		Next->SetActive(true);
	}
	if (Step == ELOOpeningStep::Done)
	{
		StartTattooChoice();
	}
}

void ALOOpeningController::Leave()
{
	ULOUserSettings& User = ULOUserSettings::Get();
	User.bCharacterMade = true;
	User.SaveSettings();
	UGameplayStatics::OpenLevel(this, FrontEndMap, true, TEXT("Page=Servers"));
}

void ALOOpeningHUD::DrawHUD()
{
	Super::DrawHUD();
	const ALOOpeningController* PC = Cast<ALOOpeningController>(PlayerOwner);
	if (!PC || !Canvas)
	{
		return;
	}
	auto Line = [this](const FText& Text, float Y, float Scale, const FLinearColor& Color)
	{
		float Width = 0.f, Height = 0.f;
		GetTextSize(Text.ToString(), Width, Height, GEngine->GetMediumFont(), Scale);
		// Dark strip with a range-yellow edge, the same as the game HUD notices.
		DrawRect(FLinearColor(0.01f, 0.012f, 0.008f, 0.78f), (Canvas->SizeX - Width) * 0.5f - 18.f, Y - 6.f, Width + 36.f, Height + 12.f);
		DrawRect(FLinearColor(0.8f, 0.56f, 0.06f), (Canvas->SizeX - Width) * 0.5f - 18.f, Y - 6.f, 4.f, Height + 12.f);
		DrawText(Text.ToString(), Color, (Canvas->SizeX - Width) * 0.5f, Y, GEngine->GetMediumFont(), Scale);
	};
	if (!PC->GetObjective().IsEmpty())
	{
		Line(PC->GetObjective(), 40.f, 1.4f, FLinearColor(0.92f, 0.9f, 0.84f));
	}
	const FText Prompt = PC->GetPrompt();
	if (!Prompt.IsEmpty() && !PC->IsChoosingTattoo())
	{
		Line(Prompt, Canvas->SizeY * 0.72f, 1.5f, FLinearColor::White);
	}
	if (!PC->IsChoosingTattoo())
	{
		return;
	}
	// The tattoo cards: dim the scene, four cards in a row, the hovered one lit.
	const float W = Canvas->SizeX, H = Canvas->SizeY, U = FMath::Max(0.6f, H / 1080.f);
	DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.55f), 0.f, 0.f, W, H);
	const int32 Hover = PC->GetHoveredTattoo();
	UFont* Font = GEngine->GetLargeFont();
	for (int32 Index = 0; Index < ALOOpeningController::NumTattoos(); ++Index)
	{
		const FVector4f Card = ALOOpeningController::GetTattooCard(Index, W, H);
		const bool bLit = Index == Hover;
		const FLinearColor Accent(0.78f, 0.92f, 0.2f);
		DrawRect(bLit ? Accent : FLinearColor(0.02f, 0.02f, 0.015f, 0.9f), Card.X - 3.f * U, Card.Y - 3.f * U, Card.Z + 6.f * U, Card.W + 6.f * U);
		DrawRect(FLinearColor(0.07f, 0.075f, 0.06f, 0.95f), Card.X, Card.Y, Card.Z, Card.W);
		DrawRect(Accent, Card.X, Card.Y, Card.Z, 4.f * U);
		DrawText(FString::Printf(TEXT("%d"), Index + 1), FLinearColor(1, 1, 1, 0.5f), Card.X + 14.f * U, Card.Y + 12.f * U, Font, 1.2f * U);
		// The mark itself: a big initial in a ring, standing in for the patch art.
		const FString Initial = ALOOpeningController::GetTattooName(Index).ToString().Left(1);
		float TW = 0.f, TH = 0.f;
		GetTextSize(Initial, TW, TH, Font, 4.f * U);
		DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.5f), Card.X + Card.Z * 0.5f - 60.f * U, Card.Y + 56.f * U, 120.f * U, 120.f * U);
		DrawText(Initial, bLit ? Accent : FLinearColor(0.9f, 0.88f, 0.8f), Card.X + (Card.Z - TW) * 0.5f, Card.Y + 116.f * U - TH * 0.5f, Font, 4.f * U);
		const FString Name = ALOOpeningController::GetTattooName(Index).ToString();
		GetTextSize(Name, TW, TH, Font, 1.6f * U);
		DrawText(Name, FLinearColor::White, Card.X + (Card.Z - TW) * 0.5f, Card.Y + 196.f * U, Font, 1.6f * U);
		const FString Words = ALOOpeningController::GetTattooLine(Index).ToString();
		GetTextSize(Words, TW, TH, GEngine->GetMediumFont(), 1.f * U);
		DrawText(Words, FLinearColor(0.8f, 0.8f, 0.75f), Card.X + (Card.Z - TW) * 0.5f, Card.Y + 246.f * U, GEngine->GetMediumFont(), 1.f * U);
	}
	Line(Prompt, Canvas->SizeY * 0.72f, 1.5f, FLinearColor::White);  // over the dimming, not under it
}

#undef LOCTEXT_NAMESPACE
