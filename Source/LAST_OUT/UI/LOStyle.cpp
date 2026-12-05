#include "UI/LOStyle.h"

#include "Core/LOTypes.h"
#include "Engine/Texture2D.h"
#include "ImageUtils.h"
#include "Misc/Paths.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

namespace LOStyle
{
	// Lime, as in the owner's reference menus (tabs, headings, the big go button).
	const FLinearColor Accent(0.552f, 0.838f, 0.034f); // sRGB 196, 236, 52
	const FLinearColor AccentText(0.02f, 0.02f, 0.012f);
	const FLinearColor Olive(0.085f, 0.1f, 0.04f);
	const FLinearColor OliveDark(0.03f, 0.036f, 0.016f);
	const FLinearColor Panel(0.012f, 0.014f, 0.01f, 0.94f);
	const FLinearColor PanelLight(0.032f, 0.036f, 0.026f);
	const FLinearColor Field(0.018f, 0.02f, 0.015f);
	const FLinearColor Sand(0.6f, 0.5f, 0.3f);
	const FLinearColor Text(0.92f, 0.9f, 0.84f);
	const FLinearColor Dim(0.42f, 0.43f, 0.38f);
	const FLinearColor Money(0.38f, 0.85f, 0.22f);
	const FLinearColor Danger(0.85f, 0.1f, 0.04f);
	const FLinearColor Bluefor(0.12f, 0.35f, 0.95f);
	const FLinearColor Infamy(0.75f, 0.12f, 0.06f);

	FSlateFontInfo Title(int32 Size) { return FCoreStyle::GetDefaultFontStyle("BlackItalic", Size); }
	FSlateFontInfo Heading(int32 Size) { return FCoreStyle::GetDefaultFontStyle("BoldCondensedItalic", Size); }
	FSlateFontInfo Body(int32 Size) { return FCoreStyle::GetDefaultFontStyle("Bold", Size); }

	UTexture2D* Texture(const FString& RelativePath)
	{
		static TMap<FString, TObjectPtr<UTexture2D>> Loaded;
		if (TObjectPtr<UTexture2D>* Found = Loaded.Find(RelativePath))
		{
			return *Found;
		}
		UTexture2D* Made = FImageUtils::ImportFileAsTexture2D(FPaths::ProjectContentDir() / TEXT("Slate/LastOut") / RelativePath + TEXT(".png"));
		if (Made)
		{
			Made->AddToRoot();
			Made->Filter = TF_Trilinear;
			Made->SRGB = true;
			Made->UpdateResource();
		}
		Loaded.Add(RelativePath, Made);
		return Made;
	}

	static const FSlateBrush* MakeBrush(const FString& RelativePath)
	{
		static TMap<FString, TSharedPtr<FSlateBrush>> Brushes;
		if (const TSharedPtr<FSlateBrush>* Found = Brushes.Find(RelativePath))
		{
			return Found->Get();
		}
		TSharedPtr<FSlateBrush> Made = MakeShared<FSlateBrush>(*FCoreStyle::Get().GetBrush("WhiteBrush"));
		if (UTexture2D* Picture = Texture(RelativePath))
		{
			Made->SetResourceObject(Picture);
			Made->ImageSize = FVector2D(Picture->GetSizeX(), Picture->GetSizeY());
			Made->DrawAs = ESlateBrushDrawType::Image;
			Made->Tiling = ESlateBrushTileType::NoTile;
			if (RelativePath == TEXT("Grime") || RelativePath == TEXT("Camo") || RelativePath == TEXT("Hazard"))
			{
				Made->Tiling = RelativePath == TEXT("Hazard") ? ESlateBrushTileType::Horizontal : ESlateBrushTileType::Both;
			}
			else if (RelativePath == TEXT("ButtonFill") || RelativePath == TEXT("Tile"))
			{
				Made->DrawAs = ESlateBrushDrawType::Box;
				Made->Margin = FMargin(0.1f);
			}
			else if (RelativePath == TEXT("Brackets"))
			{
				Made->DrawAs = ESlateBrushDrawType::Box;
				Made->Margin = FMargin(0.4f);
			}
		}
		Brushes.Add(RelativePath, Made);
		return Made.Get();
	}

	const FSlateBrush* Brush(FName Name) { return MakeBrush(Name.ToString()); }
	const FSlateBrush* Icon(FName Name) { return MakeBrush(TEXT("Icons/") + Name.ToString()); }

	FName ItemIcon(FName ItemId)
	{
		static const TMap<FName, FName> Known = {
			{ "AmmoHeavy", "Ammo" }, { "AmmoLight", "Ammo" }, { "AmmoShell", "Ammo" }, { "CutGems", "Gem" }, { "Jewellery", "Gem" }, { "EmberSpirit", "Bottle" },
			{ "HaulPack", "Backpack" }, { "LongroadPack", "Backpack" }, { "FieldPack", "Backpack" }, { "BlueforKit", "Badge" }, { "CashBrick", "Notes" },
			{ "Decoder", "Decoder" }, { "FuseT1", "Cell" }, { "FuseT2", "Cell" }, { "FuseT3", "Cell" }, { "FuseRed", "Charge" }, { "PapersHauler", "Vehicle" }, { "PapersKestrel", "Vehicle" }, { "PapersBulwark", "Vehicle" }, { "HackTablet", "Tablet" }, { "MedicalCargo", "Medkit" }, { "KeyGreen", "Key" }, { "KeyPurple", "Key" }, { "KeyGold", "Key" }, { "WeaponCase", "Crate" }, { "ArmouryCrate", "Crate" }, { "BreachCharge", "Charge" }, { "Drill", "Drill" }, { "FieldOptics", "Optics" }, { "FuelCan", "Jerrycan" }, { "GoldBar", "Gold" }, { "MedKit", "Medkit" },
			{ "PartsCrate", "Parts" }, { "PlateSet", "Vest" }, { "PowerCell", "Cell" }, { "Rations", "Tin" }, { "SignalModule", "Radio" }, { "TradeGoods", "Crate" },
			{ "Wire", "Spool" }, { "Roadblock", "Barrier" }, { "SpikeStrip", "Spikes" } };
		if (const FName* Found = Known.Find(ItemId))
		{
			return *Found;
		}
		const FLOItemRow* Row = ULOGameSettings::FindItem(ItemId);
		if (Row && !Row->IconName.IsNone()) { return Row->IconName; }
		const FString Id = ItemId.ToString();
		if (Row && Row->Slot == ELOGearSlot::Sidearm) { return "Pistol"; }
		if (Row && Row->Slot == ELOGearSlot::Primary) { return Id.Contains(TEXT("Dockhammer")) || Id.Contains(TEXT("Shot")) ? FName("Shotgun") : FName("Rifle"); }
		if (Row && Row->Slot == ELOGearSlot::Armor) { return "Vest"; }
		if (Row && Row->Slot == ELOGearSlot::Helmet) { return "Helmet"; }
		if (Row && Row->BackpackRows > 0) { return "Backpack"; }
		if (Id.Contains(TEXT("Ammo"))) { return "Ammo"; }
		if (Id.Contains(TEXT("Key"))) { return "Key"; }
		if (Id.Contains(TEXT("Cash")) || Id.Contains(TEXT("Note"))) { return "Notes"; }
		return "Crate";
	}

	const FSlateBrush* ItemPicture(FName ItemId)
	{
		static TMap<FName, bool> Has;
		bool* Known = Has.Find(ItemId);
		if (!Known)
		{
			Known = &Has.Add(ItemId, !ItemId.IsNone() && FPaths::FileExists(FPaths::ProjectContentDir() / TEXT("Slate/LastOut/Items") / ItemId.ToString() + TEXT(".png")));
		}
		return *Known ? MakeBrush(TEXT("Items/") + ItemId.ToString()) : nullptr;
	}

	const FButtonStyle& ButtonStyle()
	{
		static const FButtonStyle Style = []()
		{
			auto Fill = [](float Light)
			{
				FSlateBrush Made = *Brush("ButtonFill");
				Made.TintColor = FLinearColor(Light, Light, Light);
				return Made;
			};
			return FButtonStyle(FCoreStyle::Get().GetWidgetStyle<FButtonStyle>("Button")).SetNormal(Fill(1.f)).SetHovered(Fill(1.8f)).SetPressed(Fill(0.7f)).SetDisabled(Fill(0.5f))
				.SetNormalPadding(0.f).SetPressedPadding(0.f);
		}();
		return Style;
	}

	const FButtonStyle& FlatStyle()
	{
		static const FButtonStyle Style = []()
		{
			auto Fill = [](float Light)
			{
				FSlateBrush Made = *FCoreStyle::Get().GetBrush("WhiteBrush");
				Made.TintColor = FLinearColor(Light, Light, Light);
				return Made;
			};
			return FButtonStyle(FCoreStyle::Get().GetWidgetStyle<FButtonStyle>("Button")).SetNormal(Fill(1.f)).SetHovered(Fill(1.35f)).SetPressed(Fill(0.8f)).SetDisabled(Fill(0.5f))
				.SetNormalPadding(0.f).SetPressedPadding(0.f);
		}();
		return Style;
	}

	TSharedRef<SWidget> MenuWord(const FText& Label, TFunction<void()> Action, int32 Size)
	{
		TSharedRef<SButton> Button = SNew(SButton).IsFocusable(false).ButtonStyle(&FlatStyle()).ButtonColorAndOpacity(FLinearColor::Transparent).ContentPadding(FMargin(0.f, 2.f))
			.OnClicked_Lambda([Action = MoveTemp(Action)]() { Action(); return FReply::Handled(); });
		TWeakPtr<SButton> Weak = Button;
		Button->SetContent(SNew(STextBlock).Text(Label.ToUpper()).Font(Heading(Size)).ShadowOffset(FVector2D(2, 2)).ShadowColorAndOpacity(FLinearColor(0, 0, 0, 0.45f))
			.ColorAndOpacity_Lambda([Weak]() { const TSharedPtr<SButton> B = Weak.Pin(); return FSlateColor(B.IsValid() && B->IsHovered() ? Accent : FLinearColor(0.95f, 0.95f, 0.93f)); }));
		return Button;
	}

	TSharedRef<SWidget> PickTile(TSharedRef<SWidget> Content, bool bOn, float Size, TFunction<void()> Action)
	{
		const FSlateBrush* White = FCoreStyle::Get().GetBrush("WhiteBrush");
		return SNew(SBox).WidthOverride(Size).HeightOverride(Size)
			[
				SNew(SOverlay)
				+ SOverlay::Slot()
				[
					SNew(SButton).IsFocusable(false).ButtonStyle(&FlatStyle()).ContentPadding(0.f).ButtonColorAndOpacity(FLinearColor(0.1f, 0.105f, 0.11f, 0.88f))
					.OnClicked_Lambda([Action = MoveTemp(Action)]() { if (Action) { Action(); } return FReply::Handled(); })
					[Content]
				]
				// Chosen: a lime frame and a tick in the corner.
				+ SOverlay::Slot()[SNew(SBox).Visibility(bOn ? EVisibility::HitTestInvisible : EVisibility::Collapsed)
					[
						SNew(SOverlay)
						+ SOverlay::Slot().VAlign(VAlign_Top)[SNew(SBox).HeightOverride(3.f)[SNew(SImage).Image(White).ColorAndOpacity(Accent)]]
						+ SOverlay::Slot().VAlign(VAlign_Bottom)[SNew(SBox).HeightOverride(3.f)[SNew(SImage).Image(White).ColorAndOpacity(Accent)]]
						+ SOverlay::Slot().HAlign(HAlign_Left)[SNew(SBox).WidthOverride(3.f)[SNew(SImage).Image(White).ColorAndOpacity(Accent)]]
						+ SOverlay::Slot().HAlign(HAlign_Right)[SNew(SBox).WidthOverride(3.f)[SNew(SImage).Image(White).ColorAndOpacity(Accent)]]
						+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(6.f)
						[
							SNew(SBox).WidthOverride(18.f).HeightOverride(18.f)
							[
								SNew(SOverlay)
								+ SOverlay::Slot()[SNew(SImage).Image(Brush("Disc")).ColorAndOpacity(Accent)]
								+ SOverlay::Slot().Padding(4.f)[SNew(SImage).Image(Icon("Tick")).ColorAndOpacity(AccentText)]
							]
						]
					]]
			];
	}

	TSharedRef<SWidget> Section(const FText& Value, int32 Size)
	{
		return SNew(STextBlock).Text(Value.ToUpper()).Font(Heading(Size)).ColorAndOpacity(Accent).ShadowOffset(FVector2D(1, 1)).ShadowColorAndOpacity(FLinearColor(0, 0, 0, 0.25f));
	}

	TSharedRef<SWidget> KeyHint(const FText& Key, const FText& Label, TFunction<void()> Action)
	{
		TSharedRef<SWidget> Inside = SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, 8, 0)
			[
				SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor(FLinearColor(0.3f, 0.31f, 0.32f)).Padding(FMargin(6.f, 1.f))
				[SNew(STextBlock).Text(Key.ToUpper()).Font(Body(9)).ColorAndOpacity(FLinearColor(0.9f, 0.9f, 0.9f))]
			]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[SNew(STextBlock).Text(Label.ToUpper()).Font(Heading(15)).ColorAndOpacity(FLinearColor(0.9f, 0.9f, 0.9f))];
		if (!Action)
		{
			return Inside;
		}
		return SNew(SButton).IsFocusable(false).ButtonStyle(&FlatStyle()).ButtonColorAndOpacity(FLinearColor::Transparent).ContentPadding(0.f)
			.OnClicked_Lambda([Action = MoveTemp(Action)]() { Action(); return FReply::Handled(); })[Inside];
	}

	FLinearColor Rarity(int32 Tier)
	{
		static const FLinearColor Colors[] = { FLinearColor(0.2f, 0.21f, 0.19f), FLinearColor(0.1f, 0.42f, 0.1f), FLinearColor(0.05f, 0.24f, 0.75f), FLinearColor(0.36f, 0.08f, 0.62f), FLinearColor(0.95f, 0.45f, 0.04f) };
		return Colors[FMath::Clamp(Tier, 0, 4)];
	}

	TSharedRef<SWidget> Label(const FText& Value, int32 Size, FLinearColor Color)
	{
		return SNew(STextBlock).Text(Value).Font(Body(Size)).ColorAndOpacity(Color).AutoWrapText(true);
	}

	TSharedRef<SWidget> HeadingText(const FText& Value, int32 Size, FLinearColor Color)
	{
		return SNew(STextBlock).Text(Value.ToUpper()).Font(Heading(Size)).ColorAndOpacity(Color).AutoWrapText(true);
	}

	TSharedRef<SWidget> PageTitle(const FText& Value, const FText& Kicker, int32 Size)
	{
		const FText Upper = Value.ToUpper();
		return SNew(SOverlay)
			// The giant faint copy, like a watermark behind the title. Not clipped: a long title runs on past the
			// panel over the dark fade instead of being cut through a letter.
			+ SOverlay::Slot().Padding(-6.f, -30.f, 0.f, 0.f)[SNew(STextBlock).Text(Upper).Font(Title(74)).ColorAndOpacity(FLinearColor(1.f, 1.f, 1.f, 0.045f)).Clipping(EWidgetClipping::Inherit)]
			+ SOverlay::Slot()
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight()[SNew(STextBlock).Visibility(Kicker.IsEmpty() ? EVisibility::Collapsed : EVisibility::Visible).Text(Kicker.ToUpper()).Font(Heading(13)).ColorAndOpacity(Accent)]
				+ SVerticalBox::Slot().AutoHeight()[SNew(STextBlock).Text(Upper).Font(Title(Size)).ColorAndOpacity(Text)]
				+ SVerticalBox::Slot().AutoHeight().Padding(2.f, 2.f, 0.f, 0.f).HAlign(HAlign_Left)
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().AutoWidth()[SNew(SBox).WidthOverride(90.f).HeightOverride(5.f)[SNew(SImage).Image(FCoreStyle::Get().GetBrush("WhiteBrush")).ColorAndOpacity(Accent)]]
					+ SHorizontalBox::Slot().AutoWidth().Padding(6.f, 0.f)[SNew(SBox).WidthOverride(14.f).HeightOverride(5.f)[SNew(SImage).Image(FCoreStyle::Get().GetBrush("WhiteBrush")).ColorAndOpacity(Accent)]]
					+ SHorizontalBox::Slot().AutoWidth()[SNew(SBox).WidthOverride(6.f).HeightOverride(5.f)[SNew(SImage).Image(FCoreStyle::Get().GetBrush("WhiteBrush")).ColorAndOpacity(Accent)]]
				]
			];
	}

	TSharedRef<SWidget> Chip(FName IconName, const FText& Value, FLinearColor Color)
	{
		return SNew(SBorder).BorderImage(Brush("ButtonFill")).BorderBackgroundColor(FLinearColor(0.02f, 0.022f, 0.016f, 0.92f)).Padding(FMargin(10.f, 5.f, 14.f, 5.f))
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, 8, 0)[SNew(SBox).WidthOverride(22.f).HeightOverride(22.f)[SNew(SImage).Image(Icon(IconName)).ColorAndOpacity(Color)]]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[SNew(STextBlock).Text(Value).Font(Heading(18)).ColorAndOpacity(Color)]
			];
	}

	TSharedRef<SWidget> SlantButton(const FText& Label, TFunction<void()> Action, bool bOn, int32 Size, FName IconName)
	{
		const FLinearColor Ink = bOn ? AccentText : Text;
		TSharedRef<SHorizontalBox> Inside = SNew(SHorizontalBox);
		if (!IconName.IsNone())
		{
			Inside->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, 8, 0)[SNew(SBox).WidthOverride(Size + 2.f).HeightOverride(Size + 2.f)[SNew(SImage).Image(Icon(IconName)).ColorAndOpacity(Ink)]];
		}
		Inside->AddSlot().AutoWidth().VAlign(VAlign_Center)[SNew(STextBlock).Text(Label.ToUpper()).Font(Heading(Size)).ColorAndOpacity(Ink)];
		return SNew(SButton).IsFocusable(false).ButtonStyle(&ButtonStyle()).ContentPadding(FMargin(22.f, 7.f)).RenderTransform(FSlateRenderTransform(FShear2D(-0.22f, 0.f)))
			.ButtonColorAndOpacity(bOn ? Accent : FLinearColor(0.045f, 0.047f, 0.05f))
			.OnClicked_Lambda([Action = MoveTemp(Action)]() { Action(); return FReply::Handled(); })
			[Inside];
	}

	TSharedRef<SWidget> MenuRow(const FText& Label, FName IconName, TFunction<void()> Action, bool bOn)
	{
		const FLinearColor Ink = bOn ? AccentText : Text;
		return SNew(SButton).IsFocusable(false).ButtonStyle(&ButtonStyle()).ContentPadding(FMargin(14.f, 10.f, 20.f, 10.f))
			.ButtonColorAndOpacity(bOn ? Accent : FLinearColor(0.03f, 0.034f, 0.024f, 0.9f))
			.OnClicked_Lambda([Action = MoveTemp(Action)]() { Action(); return FReply::Handled(); })
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, 14, 0)[SNew(SBox).WidthOverride(26.f).HeightOverride(26.f)[SNew(SImage).Image(Icon(IconName)).ColorAndOpacity(bOn ? AccentText : Accent)]]
				+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)[SNew(STextBlock).Text(Label.ToUpper()).Font(Heading(21)).ColorAndOpacity(Ink)]
			];
	}

	TSharedRef<SWidget> BigButton(const FText& Label, TFunction<void()> Action, FLinearColor Fill)
	{
		const FLinearColor Color = Fill.R < 0.f ? Accent : Fill;
		return SNew(SButton).IsFocusable(false).ButtonStyle(&ButtonStyle()).ContentPadding(FMargin(34.f, 12.f)).HAlign(HAlign_Center).ButtonColorAndOpacity(Color)
			.RenderTransform(FSlateRenderTransform(FShear2D(-0.18f, 0.f)))
			.OnClicked_Lambda([Action = MoveTemp(Action)]() { Action(); return FReply::Handled(); })
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[SNew(STextBlock).Text(Label.ToUpper()).Font(Title(30)).ColorAndOpacity(AccentText)]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(14, 0, 0, 0)[SNew(SBox).WidthOverride(30.f).HeightOverride(30.f)[SNew(SImage).Image(Icon("Deploy")).ColorAndOpacity(AccentText)]]
			];
	}

	TSharedRef<SWidget> ItemTile(FName ItemId, const FText& Name, const FText& Corner, FLinearColor RarityColor, float Size, TFunction<void()> Action, bool bSelected)
	{
		// A rendered picture of the item fills more of the tile than a flat icon does.
		const FSlateBrush* Picture = ItemPicture(ItemId);
		const FMargin Inset = Picture ? FMargin(Size * 0.06f, Size * 0.04f, Size * 0.06f, Size * 0.16f) : FMargin(Size * 0.2f, Size * 0.12f, Size * 0.2f, Size * 0.28f);
		return SNew(SBox).WidthOverride(Size).HeightOverride(Size)
			[
				SNew(SButton).IsFocusable(false).ButtonStyle(&ButtonStyle()).ContentPadding(0.f).ButtonColorAndOpacity(FLinearColor::White)
				.OnClicked_Lambda([Action = MoveTemp(Action)]() { if (Action) { Action(); } return FReply::Handled(); })
				[
					SNew(SOverlay)
					+ SOverlay::Slot()[SNew(SImage).Image(Brush("Tile")).ColorAndOpacity(RarityColor)]
					+ SOverlay::Slot().Padding(Inset)[SNew(SScaleBox).Stretch(EStretch::ScaleToFit)[SNew(SImage).Image(Picture ? Picture : Icon(ItemIcon(ItemId))).ColorAndOpacity(FLinearColor(1.f, 1.f, 1.f, Picture ? 1.f : 0.92f))]]
					+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Top).Padding(4.f)[SNew(STextBlock).Text(Corner).Font(Heading(12)).ColorAndOpacity(Text).ShadowOffset(FVector2D(1, 1))]
					+ SOverlay::Slot().VAlign(VAlign_Bottom).Padding(5.f, 0.f, 5.f, 3.f)[SNew(STextBlock).Text(Name).Font(Body(8)).ColorAndOpacity(Text).AutoWrapText(true).ShadowOffset(FVector2D(1, 1))]
					+ SOverlay::Slot()[SNew(SImage).Visibility(bSelected ? EVisibility::HitTestInvisible : EVisibility::Collapsed).Image(Brush("Brackets")).ColorAndOpacity(Accent)]
				]
			];
	}

	TSharedRef<SWidget> Card(TSharedRef<SWidget> Content, FLinearColor Fill, float Pad)
	{
		const FLinearColor Color = Fill.R < 0.f ? PanelLight : Fill;
		return SNew(SOverlay)
			+ SOverlay::Slot()[SNew(SImage).Image(FCoreStyle::Get().GetBrush("WhiteBrush")).ColorAndOpacity(Color)]
			+ SOverlay::Slot()[SNew(SImage).Image(Brush("Grime")).ColorAndOpacity(FLinearColor(1.f, 1.f, 1.f, 0.035f))]
			+ SOverlay::Slot().Padding(Pad)[Content];
	}

	TSharedRef<SWidget> Hazard(float Height)
	{
		return SNew(SBox).HeightOverride(Height)[SNew(SImage).Image(Brush("Hazard"))];
	}
}
