// LAST OUT - the settings pages, shared by the main menu and the in-game menu. See LOSettingsPanel.h.
#include "UI/LOSettingsPanel.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Player/LOUserSettings.h"
#include "UI/LOStyle.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"

#define LOCTEXT_NAMESPACE "LastOut"

namespace
{
	using FPick = TFunction<void(int32)>;

	/** Saves and applies after every change, then lets the owner redraw. */
	void Commit(const TFunction<void()>& Refresh)
	{
		ULOUserSettings& User = ULOUserSettings::Get();
		User.ApplySettings(false);
		User.ApplyLook();
		User.SaveSettings();
		Refresh();
	}

	TSharedRef<SWidget> Row(const FText& Label, TSharedRef<SWidget> Value, const FText& Hint = FText::GetEmpty())
	{
		return SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[SNew(SBox).WidthOverride(200.f)[LOStyle::HeadingText(Label, 15, LOStyle::Text)]]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[Value]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(12, 0, 0, 0)[LOStyle::Label(Hint, 11, LOStyle::Dim)];
	}

	/** One button per choice, the current one lit. */
	TSharedRef<SWidget> Choices(const TArray<FText>& Names, int32 On, FPick Pick, TFunction<void()> Refresh)
	{
		TSharedRef<SHorizontalBox> Line = SNew(SHorizontalBox);
		for (int32 Index = 0; Index < Names.Num(); ++Index)
		{
			Line->AddSlot().AutoWidth().Padding(0, 0, 4, 0)[LOStyle::SlantButton(Names[Index], [Pick, Index, Refresh]() { Pick(Index); Commit(Refresh); }, On == Index, 13)];
		}
		return Line;
	}

	/** "<  value  >" for long lists (resolution, field of view). Pick gets -1 or +1. */
	TSharedRef<SWidget> Stepper(const FText& Value, FPick Pick, TFunction<void()> Refresh)
	{
		return SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth()[LOStyle::SlantButton(LOCTEXT("StepDown", "<"), [Pick, Refresh]() { Pick(-1); Commit(Refresh); }, false, 13)]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(8, 0)[SNew(SBox).WidthOverride(120.f).HAlign(HAlign_Center)[LOStyle::HeadingText(Value, 15, LOStyle::Accent)]]
			+ SHorizontalBox::Slot().AutoWidth()[LOStyle::SlantButton(LOCTEXT("StepUp", ">"), [Pick, Refresh]() { Pick(1); Commit(Refresh); }, false, 13)];
	}

	TArray<FText> Levels()
	{
		return { LOCTEXT("QLow", "Low"), LOCTEXT("QMed", "Medium"), LOCTEXT("QHigh", "High"), LOCTEXT("QEpic", "Epic") };
	}

	TArray<FText> OffOn()
	{
		return { LOCTEXT("Off", "Off"), LOCTEXT("On", "On") };
	}

	/** Index of the nearest entry, so a value set elsewhere still lights a button. */
	template <typename T>
	int32 Nearest(const TArray<T>& List, T Value)
	{
		int32 Best = 0;
		for (int32 Index = 1; Index < List.Num(); ++Index)
		{
			if (FMath::Abs(float(List[Index] - Value)) < FMath::Abs(float(List[Best] - Value))) { Best = Index; }
		}
		return Best;
	}

	void Graphics(TSharedRef<SVerticalBox> Root, TFunction<void()> Refresh)
	{
		ULOUserSettings& User = ULOUserSettings::Get();
		auto Add = [&Root](TSharedRef<SWidget> Widget) { Root->AddSlot().AutoHeight().Padding(0, 4)[Widget]; };
		const int32 Overall = User.GetOverallScalabilityLevel();
		Add(Row(LOCTEXT("SetPreset", "Preset"), Choices(Levels(), Overall, [](int32 Pick) { ULOUserSettings::Get().SetOverallScalabilityLevel(Pick); }, Refresh),
			Overall < 0 ? LOCTEXT("SetCustom", "Custom") : FText::GetEmpty()));
		Add(Row(LOCTEXT("SetDetect", "Auto-detect"), LOStyle::SlantButton(LOCTEXT("SetDetectGo", "Test my PC"), [Refresh]()
		{
			ULOUserSettings& Me = ULOUserSettings::Get();
			Me.RunHardwareBenchmark();
			Me.ApplyHardwareBenchmarkResults();
			Commit(Refresh);
		}, false, 13), LOCTEXT("SetDetectHint", "Picks levels from a quick benchmark")));

		float Normalized = 1.f, Scale = 100.f, Min = 50.f, Max = 100.f;
		User.GetResolutionScaleInformationEx(Normalized, Scale, Min, Max);
		const TArray<float> Scales = { 50.f, 67.f, 75.f, 85.f, 100.f };
		Add(Row(LOCTEXT("SetScale", "Render scale"), Choices({ LOCTEXT("S50", "50%"), LOCTEXT("S67", "67%"), LOCTEXT("S75", "75%"), LOCTEXT("S85", "85%"), LOCTEXT("S100", "100%") },
			Nearest(Scales, Scale), [Scales](int32 Pick) { ULOUserSettings::Get().SetResolutionScaleValueEx(Scales[Pick]); }, Refresh), LOCTEXT("SetScaleHint", "Lower is faster; TSR keeps it sharp")));

		struct FGroup { FText Name; int32 Level; void (UGameUserSettings::*Set)(int32); };
		const FGroup Groups[] = {
			{ LOCTEXT("SetView", "View distance"), User.GetViewDistanceQuality(), &UGameUserSettings::SetViewDistanceQuality },
			{ LOCTEXT("SetShadows", "Shadows"), User.GetShadowQuality(), &UGameUserSettings::SetShadowQuality },
			{ LOCTEXT("SetGI", "Global illumination"), User.GetGlobalIlluminationQuality(), &UGameUserSettings::SetGlobalIlluminationQuality },
			{ LOCTEXT("SetReflect", "Reflections"), User.GetReflectionQuality(), &UGameUserSettings::SetReflectionQuality },
			{ LOCTEXT("SetTextures", "Textures"), User.GetTextureQuality(), &UGameUserSettings::SetTextureQuality },
			{ LOCTEXT("SetEffects", "Effects"), User.GetVisualEffectQuality(), &UGameUserSettings::SetVisualEffectQuality },
			{ LOCTEXT("SetPost", "Post-processing"), User.GetPostProcessingQuality(), &UGameUserSettings::SetPostProcessingQuality },
			{ LOCTEXT("SetFoliage", "Foliage"), User.GetFoliageQuality(), &UGameUserSettings::SetFoliageQuality },
			{ LOCTEXT("SetShading", "Shading"), User.GetShadingQuality(), &UGameUserSettings::SetShadingQuality },
			{ LOCTEXT("SetAAQ", "Anti-aliasing quality"), User.GetAntiAliasingQuality(), &UGameUserSettings::SetAntiAliasingQuality },
		};
		for (const FGroup& Group : Groups)
		{
			auto Set = Group.Set;
			Add(Row(Group.Name, Choices(Levels(), Group.Level, [Set](int32 Pick) { (ULOUserSettings::Get().*Set)(Pick); }, Refresh)));
		}
		const TArray<int32> Methods = { 4, 2, 1, 0 };
		Add(Row(LOCTEXT("SetAA", "Anti-aliasing"), Choices({ LOCTEXT("AATSR", "TSR"), LOCTEXT("AATAA", "TAA"), LOCTEXT("AAFXAA", "FXAA"), LOCTEXT("AAOff", "Off") },
			Methods.IndexOfByKey(User.AntiAliasing), [Methods](int32 Pick) { ULOUserSettings::Get().AntiAliasing = Methods[Pick]; }, Refresh)));
		Root->AddSlot().AutoHeight().Padding(0, 8, 0, 0)[LOStyle::Label(LOCTEXT("SetLampNote", "Below Epic shadows, street lamps stop casting shadows (from your next trip)."), 11, LOStyle::Dim)];
	}

	void Display(TSharedRef<SVerticalBox> Root, TFunction<void()> Refresh)
	{
		ULOUserSettings& User = ULOUserSettings::Get();
		auto Add = [&Root](TSharedRef<SWidget> Widget) { Root->AddSlot().AutoHeight().Padding(0, 4)[Widget]; };
		Add(Row(LOCTEXT("SetWindow", "Window"), Choices({ LOCTEXT("WFull", "Fullscreen"), LOCTEXT("WBorder", "Borderless"), LOCTEXT("WWin", "Windowed") }, int32(User.GetFullscreenMode()),
			[](int32 Pick) { ULOUserSettings::Get().SetFullscreenMode(EWindowMode::ConvertIntToWindowMode(Pick)); }, Refresh)));

		TArray<FIntPoint> Sizes;
		UKismetSystemLibrary::GetSupportedFullscreenResolutions(Sizes);
		const FIntPoint Now = User.GetScreenResolution();
		Sizes.AddUnique(Now);
		Sizes.Sort([](const FIntPoint& A, const FIntPoint& B) { return A.X * A.Y < B.X * B.Y || (A.X * A.Y == B.X * B.Y && A.X < B.X); });
		const int32 At = Sizes.IndexOfByKey(Now);
		Add(Row(LOCTEXT("SetRes", "Resolution"), Stepper(FText::Format(LOCTEXT("ResFmt", "{0} x {1}"), FText::AsNumber(Now.X, &FNumberFormattingOptions::DefaultNoGrouping()), FText::AsNumber(Now.Y, &FNumberFormattingOptions::DefaultNoGrouping())),
			[Sizes, At](int32 Step) { ULOUserSettings::Get().SetScreenResolution(Sizes[FMath::Clamp(At + Step, 0, Sizes.Num() - 1)]); }, Refresh),
			User.GetFullscreenMode() == EWindowMode::WindowedFullscreen ? LOCTEXT("ResBorderless", "Borderless uses your desktop size") : FText::GetEmpty()));

		const TArray<float> Caps = { 0.f, 30.f, 60.f, 90.f, 120.f, 144.f, 165.f, 240.f };
		Add(Row(LOCTEXT("SetCap", "Frame cap"), Choices({ LOCTEXT("CapNone", "None"), LOCTEXT("Cap30", "30"), LOCTEXT("Cap60", "60"), LOCTEXT("Cap90", "90"), LOCTEXT("Cap120", "120"), LOCTEXT("Cap144", "144"), LOCTEXT("Cap165", "165"), LOCTEXT("Cap240", "240") },
			Nearest(Caps, User.GetFrameRateLimit()), [Caps](int32 Pick) { ULOUserSettings::Get().SetFrameRateLimit(Caps[Pick]); }, Refresh)));
		Add(Row(LOCTEXT("SetVsync", "V-sync"), Choices(OffOn(), User.IsVSyncEnabled() ? 1 : 0, [](int32 Pick) { ULOUserSettings::Get().SetVSyncEnabled(Pick == 1); }, Refresh)));

		const TArray<float> Gammas = { 1.8f, 2.0f, 2.2f, 2.4f, 2.6f };
		Add(Row(LOCTEXT("SetBright", "Brightness"), Choices({ LOCTEXT("B1", "Darker"), LOCTEXT("B2", "Dark"), LOCTEXT("B3", "Normal"), LOCTEXT("B4", "Bright"), LOCTEXT("B5", "Brighter") },
			Nearest(Gammas, User.Brightness), [Gammas](int32 Pick) { ULOUserSettings::Get().Brightness = Gammas[Pick]; }, Refresh), LOCTEXT("BrightHint", "Nights should be dark, not black")));
		Add(Row(LOCTEXT("SetBlur", "Motion blur"), Choices(OffOn(), User.bMotionBlur ? 1 : 0, [](int32 Pick) { ULOUserSettings::Get().bMotionBlur = Pick == 1; }, Refresh)));
		Add(Row(LOCTEXT("SetGrain", "Film grain"), Choices(OffOn(), User.bFilmGrain ? 1 : 0, [](int32 Pick) { ULOUserSettings::Get().bFilmGrain = Pick == 1; }, Refresh)));
	}

	void Camera(TSharedRef<SVerticalBox> Root, TFunction<void()> Refresh)
	{
		ULOUserSettings& User = ULOUserSettings::Get();
		Root->AddSlot().AutoHeight().Padding(0, 4)[Row(LOCTEXT("SetFov", "Field of view"),
			Stepper(FText::Format(LOCTEXT("FovFmt", "{0} deg"), FText::AsNumber(FMath::RoundToInt(User.FieldOfView))),
				[](int32 Step) { ULOUserSettings& Me = ULOUserSettings::Get(); Me.FieldOfView = FMath::Clamp(FMath::RoundToFloat(Me.FieldOfView / 5.f) * 5.f + Step * 5.f, 70.f, 110.f); }, Refresh),
			LOCTEXT("FovHint", "70 to 110; 90 is the default"))];
	}
}

void LOSettingsPanel::Build(TSharedRef<SVerticalBox> Root, int32& Tab, TFunction<void()> Refresh, TFunction<void(TSharedRef<SVerticalBox>)> Controls)
{
	int32* TabPtr = &Tab;
	TArray<FText> Names = { LOCTEXT("TabGraphics", "Graphics"), LOCTEXT("TabDisplay", "Display"), LOCTEXT("TabCamera", "Camera") };
	TArray<FName> Icons = { TEXT("Cog"), TEXT("Grid"), TEXT("Optics") };
	if (Controls)
	{
		Names.Add(LOCTEXT("TabControls", "Controls"));
		Icons.Add(TEXT("Key"));
	}
	if (Tab >= Names.Num()) { Tab = 0; }
	TSharedRef<SHorizontalBox> Strip = SNew(SHorizontalBox);
	for (int32 Index = 0; Index < Names.Num(); ++Index)
	{
		Strip->AddSlot().AutoWidth().Padding(0, 0, 6, 0)[LOStyle::SlantButton(Names[Index], [TabPtr, Index, Refresh]() { *TabPtr = Index; Refresh(); }, Tab == Index, 15, Icons[Index])];
	}
	Root->AddSlot().AutoHeight().Padding(0, 0, 0, 6)[Strip];
	Root->AddSlot().AutoHeight().Padding(0, 0, 0, 10)[LOStyle::Hazard(4.f)];
	switch (Tab)
	{
	case 1: Display(Root, Refresh); break;
	case 2: Camera(Root, Refresh); break;
	case 3: Controls(Root); break;
	default: Graphics(Root, Refresh); break;
	}
}

#undef LOCTEXT_NAMESPACE
