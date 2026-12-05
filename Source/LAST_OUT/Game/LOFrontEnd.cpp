#include "Game/LOFrontEnd.h"

#include "Camera/CameraComponent.h"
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

	void Show(FName Page)
	{
		TSharedRef<SVerticalBox> Root = SNew(SVerticalBox);
		TSharedRef<SVerticalBox> Right = SNew(SVerticalBox);
		Current = Page;
		if (Page == TEXT("Character")) { BuildCharacter(Root); }
		else if (Page == TEXT("Servers")) { BuildServers(Root); }
		else if (Page == TEXT("Settings")) { BuildSettings(Root); }
		else { BuildTitle(Root, Right); }
		const ULOUserSettings& User = ULOUserSettings::Get();
		const FSlateBrush* White = FCoreStyle::Get().GetBrush("WhiteBrush");
		ChildSlot
		[
			SNew(SOverlay)
			// Scene stays visible on the right; the left fades to black under the menu, the bottom gets a dark band.
			+ SOverlay::Slot().HAlign(HAlign_Left)[SNew(SBox).WidthOverride(1150.f)[SNew(SImage).Image(LOStyle::Brush("FadeLeft"))]]
			+ SOverlay::Slot().VAlign(VAlign_Bottom)[SNew(SBox).HeightOverride(220.f)[SNew(SImage).Image(LOStyle::Brush("FadeUp"))]]
			+ SOverlay::Slot()[SNew(SImage).Image(LOStyle::Brush("Vignette")).ColorAndOpacity(FLinearColor(1, 1, 1, 0.7f))]
			+ SOverlay::Slot().HAlign(HAlign_Left)[SNew(SBox).WidthOverride(760.f)[SNew(SImage).Image(LOStyle::Brush("Camo")).ColorAndOpacity(FLinearColor(0.4f, 0.45f, 0.25f, 0.035f))]]
			// Top: logo on the left, who you are on the right.
			+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(70, 46, 0, 0)[SNew(SBox).WidthOverride(560.f).HeightOverride(120.f)[SNew(SImage).Image(LOStyle::Brush("Logo"))]]
			+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Top).Padding(0, 40, 60, 0)
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth().Padding(0, 0, 8, 0)[LOStyle::Chip("Person", FText::FromString(User.bCharacterMade ? User.PlayerName : TEXT("NEW RECRUIT")), LOStyle::Text)]
				+ SHorizontalBox::Slot().AutoWidth()[LOStyle::Chip("Pin", FText::FromString(User.LastServer.IsNone() ? TEXT("NO SERVER") : User.LastServer.ToString().ToUpper()), LOStyle::Accent)]
			]
			+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Center).Padding(78, 120, 0, 0)[SNew(SBox).WidthOverride(560.f)[Root]]
			+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Center).Padding(0, 0, 60, 0)[SNew(SBox).WidthOverride(380.f)[Right]]
			// Bottom strip: tape, version, hint.
			+ SOverlay::Slot().VAlign(VAlign_Bottom)[LOStyle::Hazard(4.f)]
			+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Bottom).Padding(78, 0, 0, 18)[SNew(STextBlock).Text(LOCTEXT("Build", "LAST OUT  //  PRE-ALPHA  //  SERVER AUTHORITATIVE")).Font(LOStyle::Heading(12)).ColorAndOpacity(LOStyle::Dim)]
			+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Bottom).Padding(0, 0, 60, 16)[SNew(SImage).Image(White).ColorAndOpacity(FLinearColor::Transparent)]
		];
	}

private:
	TSharedRef<SWidget> Button(const FText& Label, TFunction<void()> Action, bool bOn = false)
	{
		return SNew(SBox).MinDesiredWidth(250.f)[LOStyle::SlantButton(Label, MoveTemp(Action), bOn, 18)];
	}

	TSharedRef<SWidget> NewsCard(const FText& Kicker, const FText& Head, const FText& Body, FName IconName)
	{
		return LOStyle::Card(
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Top).Padding(0, 2, 14, 0)[SNew(SBox).WidthOverride(46.f).HeightOverride(46.f)[SNew(SImage).Image(LOStyle::Icon(IconName)).ColorAndOpacity(LOStyle::Accent)]]
			+ SHorizontalBox::Slot().FillWidth(1.f)
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight()[SNew(STextBlock).Text(Kicker).Font(LOStyle::Heading(11)).ColorAndOpacity(LOStyle::Accent)]
				+ SVerticalBox::Slot().AutoHeight()[LOStyle::HeadingText(Head, 20, LOStyle::Text)]
				+ SVerticalBox::Slot().AutoHeight().Padding(0, 2, 0, 0)[LOStyle::Label(Body, 10, LOStyle::Dim)]
			], FLinearColor(0.02f, 0.023f, 0.016f, 0.9f), 14.f);
	}

	void BuildTitle(TSharedRef<SVerticalBox> Root, TSharedRef<SVerticalBox> Right)
	{
		const ULOUserSettings& User = ULOUserSettings::Get();
		Root->AddSlot().AutoHeight().Padding(0, 0, 0, 26)[LOStyle::Label(LOCTEXT("TitleLine", "Build a life on the quiet side. Make your money on the other."), 13, LOStyle::Sand)];
		Root->AddSlot().AutoHeight().Padding(0, 3)[LOStyle::MenuRow(User.bCharacterMade ? FText::Format(LOCTEXT("Continue", "Play as {0}"), FText::FromString(User.PlayerName)) : LOCTEXT("NewPlayer", "Enlist"), "Deploy",
			[this, bMade = User.bCharacterMade]() { Show(bMade ? FName(TEXT("Servers")) : FName(TEXT("Character"))); }, true)];
		Root->AddSlot().AutoHeight().Padding(0, 3)[LOStyle::MenuRow(LOCTEXT("ChangeLook", "Character"), "Hanger", [this]() { Show(TEXT("Character")); })];
		Root->AddSlot().AutoHeight().Padding(0, 3)[LOStyle::MenuRow(LOCTEXT("ServerList", "Servers"), "Map", [this]() { Show(TEXT("Servers")); })];
		if (User.bCharacterMade)
		{
			Root->AddSlot().AutoHeight().Padding(0, 3)[LOStyle::MenuRow(LOCTEXT("Replay", "Intake again"), "Fence", [this]() { Controller->StartOpening(); })];
		}
		Root->AddSlot().AutoHeight().Padding(0, 3)[LOStyle::MenuRow(LOCTEXT("SettingsRow", "Settings"), "Cog", [this]() { Show(TEXT("Settings")); })];
		Root->AddSlot().AutoHeight().Padding(0, 3)[LOStyle::MenuRow(LOCTEXT("Quit", "Quit"), "Door", [this]() { Controller->ConsoleCommand(TEXT("quit")); })];

		Right->AddSlot().AutoHeight().Padding(0, 0, 0, 10)[NewsCard(LOCTEXT("News1K", "NEW JOB"), LOCTEXT("News1H", "Harbour Exchange"), LOCTEXT("News1B", "Cases, a drilled vault and gold on the seafront. Bring a crew and a drill."), "Gold")];
		Right->AddSlot().AutoHeight().Padding(0, 0, 0, 10)[NewsCard(LOCTEXT("News2K", "LOGISTICS"), LOCTEXT("News2H", "Supply lines open"), LOCTEXT("News2B", "Unlock weapons, vehicles and building plans. Some lines need Infamy."), "Crate")];
		Right->AddSlot().AutoHeight().Padding(0, 0, 0, 22)[NewsCard(LOCTEXT("News3K", "THREE WAYS TO LIVE"), LOCTEXT("News3H", "Settler, Raider, BLUEFOR"), LOCTEXT("News3B", "Build a home, rob the city, or sign up and stop the ones who do."), "Badge")];
		Right->AddSlot().AutoHeight().HAlign(HAlign_Right)[SNew(SBox).MinDesiredWidth(320.f)[LOStyle::BigButton(LOCTEXT("Deploy", "Deploy"), [this, bMade = User.bCharacterMade]() { if (bMade) { Show(TEXT("Servers")); } else { Show(TEXT("Character")); } })]];
	}

	void BuildCharacter(TSharedRef<SVerticalBox> Root)
	{
		ULOUserSettings& User = ULOUserSettings::Get();
		Root->AddSlot().AutoHeight().Padding(0, 0, 0, 18)[LOStyle::PageTitle(LOCTEXT("WhoTitle", "Who are you?"), LOCTEXT("WhoKick", "Intake file"))];
		Root->AddSlot().AutoHeight()[LOStyle::HeadingText(LOCTEXT("WhoName", "Call sign (letters, numbers, _)"), 14, LOStyle::Dim)];
		Root->AddSlot().AutoHeight().Padding(0, 4, 0, 16)[SNew(SBox).WidthOverride(330.f)
			[SNew(SEditableTextBox).Font(LOStyle::Heading(18)).Text(FText::FromString(User.PlayerName)).OnTextChanged_Lambda([](const FText& Text)
			{
				FString Clean;
				for (const TCHAR Letter : Text.ToString().Left(24))
				{
					if (FChar::IsAlnum(Letter) || Letter == TEXT('_')) { Clean.AppendChar(Letter); }
				}
				ULOUserSettings::Get().PlayerName = Clean;
			})]];
		const FLOStyle Style = FLOStyle::Unpack(User.Style);
		auto Line = [&Root](const FText& Label, TSharedRef<SWidget> Content)
		{
			Root->AddSlot().AutoHeight().Padding(0, 3)
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[SNew(SBox).WidthOverride(130.f)[LOStyle::HeadingText(Label, 13, LOStyle::Dim)]]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[Content]
			];
		};
		auto Words = [this](const TArray<FText>& Names, int32 On, TFunction<void(int32)> Pick)
		{
			TSharedRef<SHorizontalBox> Row = SNew(SHorizontalBox);
			for (int32 Index = 0; Index < Names.Num(); ++Index)
			{
				Row->AddSlot().AutoWidth().Padding(0, 0, 4, 0)[LOStyle::SlantButton(Names[Index], [this, Pick, Index]() { Pick(Index); Show(TEXT("Character")); }, On == Index, 12)];
			}
			return Row;
		};
		// Swatches show the colour a little brighter than it renders, so dark cloth is still readable here.
		auto Swatches = [this](int32 Count, int32 On, TFunction<FLinearColor(int32)> ColorOf, TFunction<void(int32)> Pick, float Gain)
		{
			TSharedRef<SHorizontalBox> Row = SNew(SHorizontalBox);
			for (int32 Index = 0; Index < Count; ++Index)
			{
				const FLinearColor Shown = (ColorOf(Index) * Gain).GetClamped(0.f, 1.f).CopyWithNewOpacity(1.f);
				Row->AddSlot().AutoWidth().Padding(0, 0, 5, 0)
				[
					SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor(On == Index ? LOStyle::Accent : FLinearColor(0.05f, 0.055f, 0.04f)).Padding(2)
					[
						SNew(SButton).ButtonStyle(&LOStyle::ButtonStyle()).ContentPadding(0).OnClicked_Lambda([this, Pick, Index]() { Pick(Index); Show(TEXT("Character")); return FReply::Handled(); })
						[SNew(SBox).WidthOverride(30.f).HeightOverride(30.f)[SNew(SImage).Image(FCoreStyle::Get().GetBrush("WhiteBrush")).ColorAndOpacity(Shown)]]
					]
				];
			}
			return Row;
		};
		auto Change = [](TFunction<void(FLOStyle&)> Edit)
		{
			ULOUserSettings& Saved = ULOUserSettings::Get();
			FLOStyle Next = FLOStyle::Unpack(Saved.Style);
			Edit(Next);
			Saved.Style = Next.Pack();
		};

		Line(LOCTEXT("BodyHead", "Body"), Words({ LOCTEXT("Male", "Male"), LOCTEXT("Female", "Female") }, User.Body, [](int32 I) { ULOUserSettings::Get().Body = I; }));
		Line(LOCTEXT("SkinTone", "Skin tone"), Swatches(ULOGameSettings::SkinCount, User.Skin, [](int32 I) { return ULOGameSettings::GetSkinColor(I); }, [](int32 I) { ULOUserSettings::Get().Skin = I; }, 1.f));
		Line(LOCTEXT("FaceHead", "Face"), Words({ LOCTEXT("Face1", "I"), LOCTEXT("Face2", "II"), LOCTEXT("Face3", "III") }, Style.Face - 1, [Change](int32 I) { Change([I](FLOStyle& S) { S.Face = I + 1; }); }));
		Line(LOCTEXT("HairHead", "Hair"), Words({ LOCTEXT("HairShort", "Short"), LOCTEXT("HairCurls", "Curls"), LOCTEXT("HairBob", "Bob"), LOCTEXT("HairTail", "Tail"), LOCTEXT("HairLong", "Long"), LOCTEXT("HairBald", "None") },
			Style.Hair - 1, [Change](int32 I) { Change([I](FLOStyle& S) { S.Hair = I + 1; }); }));
		Line(LOCTEXT("HairColHead", "Hair colour"), Swatches(FLOStyle::HairColors, Style.HairColor - 1, [](int32 I) { return FLOStyle::HairColorOf(I + 1); }, [Change](int32 I) { Change([I](FLOStyle& S) { S.HairColor = I + 1; }); }, 3.5f));
		Line(LOCTEXT("EyesHead", "Eyes"), Swatches(FLOStyle::EyeColors, Style.Eyes - 1, [](int32 I) { return FLOStyle::EyeColorOf(I + 1); }, [Change](int32 I) { Change([I](FLOStyle& S) { S.Eyes = I + 1; }); }, 4.f));
		if (User.Body == 0)
		{
			Line(LOCTEXT("BeardHead", "Stubble"), Words({ LOCTEXT("BeardNone", "None"), LOCTEXT("BeardLight", "Light"), LOCTEXT("BeardMid", "Medium"), LOCTEXT("BeardHeavy", "Heavy") },
				Style.Beard - 1, [Change](int32 I) { Change([I](FLOStyle& S) { S.Beard = I + 1; }); }));
		}
		Line(LOCTEXT("TopHead", "Shirt"), Swatches(FLOStyle::Tops, Style.Top - 1, [](int32 I) { return FLOStyle::TopColorOf(I + 1); }, [Change](int32 I) { Change([I](FLOStyle& S) { S.Top = I + 1; }); }, 3.f));
		Line(LOCTEXT("BottomHead", "Trousers"), Swatches(FLOStyle::Bottoms, Style.Bottom - 1, [](int32 I) { return FLOStyle::BottomColorOf(I + 1); }, [Change](int32 I) { Change([I](FLOStyle& S) { S.Bottom = I + 1; }); }, 3.f));
		Line(LOCTEXT("MarkHead", "Mark"), Words({ LOCTEXT("MarkRaven", "Raven"), LOCTEXT("MarkChain", "Chain"), LOCTEXT("MarkKey", "Key"), LOCTEXT("MarkFlame", "Flame") }, User.Mark - 1, [](int32 I) { ULOUserSettings::Get().Mark = I + 1; }));
		// Preview controls: turn the person, try a hand sign, or roll a random look.
		TSharedRef<SHorizontalBox> Preview = SNew(SHorizontalBox);
		auto Person = [this]() -> ALOMenuPerson*
		{
			UWorld* World = Controller.IsValid() ? Controller->GetWorld() : nullptr;
			if (!World)
			{
				return nullptr;
			}
			for (TActorIterator<ALOMenuPerson> It(World); It; ++It) { return *It; }
			return nullptr;
		};
		auto Act = [&Preview](const FText& Label, TFunction<void()> Do)
		{
			Preview->AddSlot().AutoWidth().Padding(0, 0, 4, 0)[LOStyle::SlantButton(Label, MoveTemp(Do), false, 12)];
		};
		Act(LOCTEXT("TurnLeft", "< Turn"), [Person]() { if (ALOMenuPerson* P = Person()) { P->Turn -= 45.f; } });
		Act(LOCTEXT("TurnRight", "Turn >"), [Person]() { if (ALOMenuPerson* P = Person()) { P->Turn += 45.f; } });
		Act(LOCTEXT("TryThumb", "Thumbs up"), [Person]() { if (ALOMenuPerson* P = Person()) { P->Sign = P->Sign == uint8(ELOGesture::ThumbsUp) ? 0 : uint8(ELOGesture::ThumbsUp); } });
		Act(LOCTEXT("TryWave", "Wave"), [Person]() { if (ALOMenuPerson* P = Person()) { P->Sign = P->Sign == uint8(ELOGesture::Wave) ? 0 : uint8(ELOGesture::Wave); } });
		Act(LOCTEXT("Random", "Random"), [this]()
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
		});
		Line(LOCTEXT("PreviewHead", "Preview"), Preview);
		Root->AddSlot().AutoHeight().Padding(0, 14, 0, 5).HAlign(HAlign_Left)[LOStyle::BigButton(User.bCharacterMade ? LOCTEXT("SaveLook", "Save") : LOCTEXT("IntoYard", "Begin intake"), [this]()
		{
			ULOUserSettings& Saved = ULOUserSettings::Get();
			if (Saved.PlayerName.Len() < 3)
			{
				Show(TEXT("Character"));
				return;
			}
			Saved.SaveSettings();
			if (Saved.bCharacterMade) { Show(TEXT("Servers")); }
			else { Controller->StartOpening(); }
		})];
		Root->AddSlot().AutoHeight().Padding(0, 12, 0, 0)[Button(LOCTEXT("Back", "Back"), [this]() { Show(NAME_None); })];
	}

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
				SNew(SButton).IsFocusable(false).ButtonStyle(&LOStyle::ButtonStyle()).ContentPadding(FMargin(16, 10)).ButtonColorAndOpacity(bHome ? FLinearColor(0.09f, 0.1f, 0.04f) : FLinearColor(0.03f, 0.034f, 0.024f, 0.92f))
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
		Root->AddSlot().AutoHeight().Padding(0, 16, 0, 5)[Button(LOCTEXT("Back", "Back"), [this]() { Show(NAME_None); })];
	}

	/** Real engine settings: quality, window, frame cap, vsync. Saved to GameUserSettings.ini. */
	void BuildSettings(TSharedRef<SVerticalBox> Root)
	{
		Root->AddSlot().AutoHeight().Padding(0, 0, 0, 16)[LOStyle::PageTitle(LOCTEXT("SetTitle", "Settings"), LOCTEXT("SetKick", "Graphics and display"))];
		LOSettingsPanel::Build(Root, SettingsTab, [this]() { Show(TEXT("Settings")); });
		Root->AddSlot().AutoHeight().Padding(0, 10, 0, 0)[LOStyle::Label(LOCTEXT("SetMore", "Sound, controls and social settings are in game: press O."), 11, LOStyle::Dim)];
		Root->AddSlot().AutoHeight().Padding(0, 16, 0, 5)[Button(LOCTEXT("Back", "Back"), [this]() { Show(NAME_None); })];
	}

	FName Current;
	int32 SettingsTab = 0;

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
	// Menu soldier: olive field jacket, tan trousers, unless other colours were picked.
	const FLOStyle Style = FLOStyle::Unpack(User.Style);
	Outfit.Style = User.Style;
	Outfit.Shirt = Style.Top > 0 ? FLOStyle::TopColorOf(Style.Top) : FLinearColor(0.07f, 0.085f, 0.035f);
	Outfit.Trousers = Style.Bottom > 0 ? FLOStyle::BottomColorOf(Style.Bottom) : FLinearColor(0.2f, 0.16f, 0.09f);
	Outfit.Mark = User.Mark;
	Outfit.Pack = TEXT("SM_LO_Pack");
	Person->Dress(Outfit);
	// The character page can turn the preview; it eases to the asked angle.
	Turned = FMath::FInterpTo(Turned, Turn, DeltaSeconds, 6.f);
	Person->SetRelativeRotation(FRotator(0, -90.f + Turned, 0));
	FLOPose Pose;
	Pose.Gesture = Sign;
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
	for (TActorIterator<AActor> It(GetWorld()); It; ++It)
	{
		if (It->ActorHasTag(TEXT("MenuCamera")))
		{
			SetViewTarget(*It);
			const FTransform Eye(FRotator(0, It->GetActorRotation().Yaw, 0), FVector(It->GetActorLocation().X, It->GetActorLocation().Y, 0));
			GetWorld()->SpawnActor<ALOMenuPerson>(Eye.TransformPosition(FVector(360, 95, 0)), Eye.Rotator() + FRotator(0, 168, 0));
		}
	}
	if (UGameViewportClient* Viewport = IsLocalController() ? GetWorld()->GetGameViewport() : nullptr)
	{
		FString First;
		const UWorld* World = GetWorld();
		First = World->URL.GetOption(TEXT("Page="), TEXT(""));
		Page = SNew(SLOFrontEnd).Controller(this).First(FName(*First));
		Viewport->AddViewportWidgetContent(Page.ToSharedRef(), 10);
		SetShowMouseCursor(true);
		SetInputMode(FInputModeUIOnly());
	}
	AutoNext = GetWorld()->GetTimeSeconds() + 1.5;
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
	ClientTravel(FString::Printf(TEXT("%s?PlayerKey=%s?Body=%d?Skin=%d?Mark=%d?Style=%d"), *Address, *Key, User.Body, User.Skin, User.Mark, User.Style), TRAVEL_Absolute);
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
	Body->SetStringField(TEXT("location"), TEXT("BlackPerch"));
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
	case ELOOpeningStep::IntakeTag: return LOCTEXT("OpTag", "Holding yard. Take your intake tag from the desk.");
	case ELOOpeningStep::InkMark: return LOCTEXT("OpInk", "Everyone here wears a mark. Find the ink bench.");
	case ELOOpeningStep::PryBar: return LOCTEXT("OpBar", "The guards are at the gate. There is a pry bar in the tool crate.");
	case ELOOpeningStep::BreakWall: return LOCTEXT("OpWall", "The back wall is rotten. Break it.");
	case ELOOpeningStep::CableCar: return LOCTEXT("OpCar", "Get to the cable car. Someone called Rook is waiting up there.");
	default: return FText::GetEmpty();
	}
}

FText ALOOpeningController::GetPrompt() const
{
	if (bChoosingMark)
	{
		return LOCTEXT("OpMarks", "Choose your mark:   [1] Raven   [2] Chain   [3] Key   [4] Flame");
	}
	if (!IsNear(FindPoint(Step)))
	{
		return FText::GetEmpty();
	}
	switch (Step)
	{
	case ELOOpeningStep::IntakeTag: return LOCTEXT("OpTagE", "[E] Take the tag");
	case ELOOpeningStep::InkMark: return LOCTEXT("OpInkE", "[E] Sit down");
	case ELOOpeningStep::PryBar: return LOCTEXT("OpBarE", "[E] Take the pry bar");
	case ELOOpeningStep::BreakWall: return LOCTEXT("OpWallE", "[E] Hit the wall");
	case ELOOpeningStep::CableCar: return LOCTEXT("OpCarE", "[E] Get in");
	default: return FText::GetEmpty();
	}
}

void ALOOpeningController::PlayerTick(float DeltaTime)
{
	Super::PlayerTick(DeltaTime);
	ALOOpeningPawn* Me = GetPawn<ALOOpeningPawn>();
	if (!Me || Step == ELOOpeningStep::Done)
	{
		return;
	}
	float MouseX = 0.f, MouseY = 0.f;
	GetInputMouseDelta(MouseX, MouseY);
	SetControlRotation(FRotator(FMath::Clamp(FRotator::NormalizeAxis(GetControlRotation().Pitch) + MouseY * 2.f, -80.f, 80.f), GetControlRotation().Yaw + MouseX * 2.f, 0.f));

	const FRotator Yaw(0, GetControlRotation().Yaw, 0);
	const float Ahead = (IsInputKeyDown(EKeys::W) ? 1.f : 0.f) - (IsInputKeyDown(EKeys::S) ? 1.f : 0.f);
	const float Right = (IsInputKeyDown(EKeys::D) ? 1.f : 0.f) - (IsInputKeyDown(EKeys::A) ? 1.f : 0.f);
	if (!bChoosingMark)
	{
		Me->AddMovementInput(Yaw.Vector(), Ahead);
		Me->AddMovementInput(FRotationMatrix(Yaw).GetUnitAxis(EAxis::Y), Right);
	}
	Swing = FMath::Max(0.f, Swing - DeltaTime * 4.f);
	Me->Bar->SetRelativeRotation(FRotator(-25.f - 70.f * Swing, 0, 15.f));

	if (bChoosingMark)
	{
		const FKey Choices[] = { EKeys::One, EKeys::Two, EKeys::Three, EKeys::Four };
		for (int32 Index = 0; Index < 4; ++Index)
		{
			if (WasInputKeyJustPressed(Choices[Index]) || (IsAutoTest() && Index == 1 && GetWorld()->GetTimeSeconds() > AutoNext))
			{
				ULOUserSettings::Get().Mark = Index + 1;
				bChoosingMark = false;
				Advance();
				return;
			}
		}
	}
	else if (WasInputKeyJustPressed(EKeys::E))
	{
		Use();
	}

	if (IsAutoTest() && !bChoosingMark && GetWorld()->GetTimeSeconds() > AutoNext)
	{
		AutoNext = GetWorld()->GetTimeSeconds() + 1.2;
		ConsoleCommand(TEXT("shot showui"));
		if (const ALOOpeningPoint* Point = FindPoint(Step))
		{
			Me->SetActorLocation(Point->GetActorLocation() + Point->GetActorForwardVector() * 170.0 + FVector(0, 0, 40.0), false, nullptr, ETeleportType::TeleportPhysics);
			SetControlRotation((Point->GetActorLocation() - Me->GetActorLocation()).Rotation());
			Use();
		}
	}
}

void ALOOpeningController::Use()
{
	ALOOpeningPoint* Point = FindPoint(Step);
	if (!IsNear(Point))
	{
		return;
	}
	if (Step == ELOOpeningStep::InkMark)
	{
		bChoosingMark = true;
		AutoNext = GetWorld()->GetTimeSeconds() + 1.2;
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
		Leave();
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
	Line(PC->GetObjective(), 40.f, 1.4f, FLinearColor(0.92f, 0.9f, 0.84f));
	const FText Prompt = PC->GetPrompt();
	if (!Prompt.IsEmpty())
	{
		Line(Prompt, Canvas->SizeY * 0.72f, 1.5f, FLinearColor::White);
	}
	DrawRect(FLinearColor(1, 1, 1, 0.6f), Canvas->SizeX * 0.5f - 2.f, Canvas->SizeY * 0.5f - 2.f, 4.f, 4.f);
}

#undef LOCTEXT_NAMESPACE
