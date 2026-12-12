// LAST OUT - gear page, unlock board and city outfitter.
#include "UI/SLOMenu.h"
#include "World/LOBase.h"
#include "World/LOInfra.h"

#include "Player/LOCharacter.h"
#include "Player/LOPlayerController.h"
#include "Player/LOPlayerState.h"
#include "Profile/LOProfile.h"
#include "Styling/CoreStyle.h"
#include "UI/LOStyle.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SConstraintCanvas.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Layout/SWrapBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "LastOut"

static const FLinearColor DimText(0.5f, 0.51f, 0.46f);
static const FLinearColor Amber(0.80f, 0.56f, 0.06f);

static const FSlateBrush* White() { return FCoreStyle::Get().GetBrush("WhiteBrush"); }

static FText GetItemName(FName Id)
{
	const FLOItemRow* Row = ULOGameSettings::FindItem(Id);
	return Row ? Row->DisplayName : FText::FromName(Id);
}

/** The item whose picture stands for a supply line: its gear, the car's papers, or what its recipe makes. */
static FName UnlockPictureItem(const FLOUnlockRow& Row)
{
	if (!Row.ItemId.IsNone()) { return Row.ItemId; }
	if (!Row.VehicleId.IsNone()) { return FName(*(TEXT("Papers") + Row.VehicleId.ToString())); }
	const FLORecipe* Recipe = Row.RecipeId.IsNone() ? nullptr : ULOGameSettings::FindRecipe(Row.RecipeId);
	return Recipe ? Recipe->OutputId : NAME_None;
}

/** What a piece of gear does, in a few lines. */
static FString Describe(const FLOItemRow& Row)
{
	FString Out;
	if (Row.IsWeapon())
	{
		Out = FString::Printf(TEXT("Damage %s%d\nRate %d / min\nMagazine %d\nRange %d m\nReload %.1f s\nAmmo %s"), Row.Pellets > 1 ? *FString::Printf(TEXT("%d x "), Row.Pellets) : TEXT(""),
			FMath::RoundToInt(Row.Damage), FMath::RoundToInt(60.f / FMath::Max(0.04f, Row.Interval)), Row.Magazine, FMath::RoundToInt(Row.Range / 100.f), Row.ReloadSeconds, *GetItemName(Row.AmmoId).ToString());
	}
	else if (Row.Protection > 0)
	{
		Out = FString::Printf(TEXT("Protection %d\nRepaired by a plate set"), Row.Protection);
	}
	else if (Row.BackpackRows > 0)
	{
		Out = FString::Printf(TEXT("Adds %d rows"), Row.BackpackRows);
	}
	return Out + FString::Printf(TEXT("%sSize %d x %d"), Out.IsEmpty() ? TEXT("") : TEXT("\n"), Row.GridSize.X, Row.GridSize.Y);
}

/** One slanted line of tabs on top of the pages a player can open anywhere. */
void SLOMenu::BuildTabs(TSharedRef<SVerticalBox> Root)
{
	TSharedRef<SHorizontalBox> Line = SNew(SHorizontalBox);
	Root->AddSlot().AutoHeight().Padding(0, 0, 0, 18)[Line];
	struct FTab { ELOMenuPage Page; FText Label; FName Icon; };
	const FTab Tabs[] = { { ELOMenuPage::Inventory, LOCTEXT("TabGear", "Gear"), "Backpack" }, { ELOMenuPage::Unlocks, LOCTEXT("TabUnlocks", "Logistics"), "Crate" },
		{ ELOMenuPage::Crew, LOCTEXT("TabCrew", "Party & Clan"), "Party" }, { ELOMenuPage::Codex, LOCTEXT("TabCodex", "Codex"), "Board" }, { ELOMenuPage::Settings, LOCTEXT("TabSettings", "Settings"), "Cog" } };
	for (const FTab& Tab : Tabs)
	{
		const ELOMenuPage Target = Tab.Page;
		Line->AddSlot().AutoWidth().Padding(0, 0, 6, 0)[LOStyle::SlantButton(Tab.Label, [this, Target]() { Controller->SetPage(Target); }, Controller->GetPage() == Target, 17, Tab.Icon)];
	}
	const ALOPlayerState* PS = Controller->GetPlayerState<ALOPlayerState>();
	Line->AddSlot().FillWidth(1.f).HAlign(HAlign_Right).VAlign(VAlign_Center)
	[
		SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth().Padding(0, 0, 8, 0)[LOStyle::Chip("Cash", FText::Format(LOCTEXT("TabMoney", "${0}"), FText::AsNumber(PS->Currency)), LOStyle::Money)]
		+ SHorizontalBox::Slot().AutoWidth()[LOStyle::Chip("Infamy", FText::AsNumber(PS->CompletedExtractions), LOStyle::Infamy)]
	];
}

// ---------------------------------------------------------------- Gear

void SLOMenu::BuildInventory(TSharedRef<SVerticalBox> Root)
{
	const ALOPlayerState* PS = Controller->GetPlayerState<ALOPlayerState>();
	BuildTabs(Root);
	TSharedRef<SVerticalBox> Slots = SNew(SVerticalBox);
	TSharedRef<SVerticalBox> Info = SNew(SVerticalBox);
	Root->AddSlot().AutoHeight()
	[
		SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth().Padding(0, 0, 26, 0)[SNew(SBox).WidthOverride(250.f)[Slots]]
		+ SHorizontalBox::Slot().AutoWidth().Padding(0, 0, 26, 0)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight()[MakeMenuText(LOCTEXT("InvTitle", "CARRIED"), 20)]
			+ SVerticalBox::Slot().AutoHeight().Padding(0, 2, 0, 8)[MakeMenuText(LOCTEXT("InvHelp", "Click an item, then a free cell. Orange is contested until you extract."), 10, DimText)]
			+ SVerticalBox::Slot().AutoHeight()[MakeGrid(PS->Inventory)]
		]
		+ SHorizontalBox::Slot().AutoWidth()[SNew(SBox).WidthOverride(230.f)[Info]]
	];

	// Equipment column.
	Slots->AddSlot().AutoHeight().Padding(0, 0, 0, 8)[MakeMenuText(LOCTEXT("EquipTitle", "EQUIPPED"), 20)];
	auto AddSlot = [&](const FText& Label, const FLOItemInstance* Item, TFunction<void()> TakeOff)
	{
		const FLOItemRow* Row = Item ? ULOGameSettings::FindItem(Item->ItemId) : nullptr;
		FString State;
		if (Row && Row->IsWeapon())
		{
			State = FString::Printf(TEXT("%d / %d"), Item->Charge, PS->Inventory.Count(Row->AmmoId));
		}
		else if (Row && Row->Protection > 0)
		{
			State = FString::Printf(TEXT("%d / %d"), Item->Charge, Row->Protection);
		}
		const FGuid Id = Item ? Item->InstanceId : FGuid();
		Slots->AddSlot().AutoHeight().Padding(0, 0, 0, 6)
		[
			SNew(SButton).IsFocusable(false).ButtonStyle(&GetMenuButtonStyle()).ContentPadding(FMargin(12.f, 8.f))
			.ButtonColorAndOpacity(Id.IsValid() && Id == Selected ? Amber * 0.6f : Row ? ULOGameSettings::GetTierColor(Row->Tier) : FLinearColor(0.035f, 0.038f, 0.042f))
			.OnClicked_Lambda([this, Id]() { Selected = Id; Rebuild(); return FReply::Handled(); })
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().FillWidth(1.f)
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight()[MakeMenuText(Label, 9, DimText)]
					+ SVerticalBox::Slot().AutoHeight()[MakeMenuText(Row ? Row->DisplayName : LOCTEXT("EmptySlot", "Empty"), 13, Row ? FLinearColor::White : DimText)]
					+ SVerticalBox::Slot().AutoHeight()[MakeMenuText(FText::FromString(State), 11, Amber)]
				]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
				[
					Row && TakeOff ? MakeButton(LOCTEXT("TakeOff", "X"), TakeOff) : StaticCastSharedRef<SWidget>(SNew(SBox))
				]
			]
		];
	};
	const TPair<ELOGearSlot, FText> Kinds[] = { { ELOGearSlot::Primary, LOCTEXT("SlotPrimary", "[1] PRIMARY") }, { ELOGearSlot::Sidearm, LOCTEXT("SlotSidearm", "[2] SIDEARM") },
		{ ELOGearSlot::Armor, LOCTEXT("SlotArmor", "ARMOR") }, { ELOGearSlot::Helmet, LOCTEXT("SlotHelmet", "HELMET") } };
	for (const TPair<ELOGearSlot, FText>& Kind : Kinds)
	{
		const FLOItemInstance* Item = PS->Inventory.Worn(Kind.Key);
		const FGuid Id = Item ? Item->InstanceId : FGuid();
		AddSlot(Kind.Value, Item, [this, Id]() { Controller->ServerEquipGear(Id, false); });
	}
	AddSlot(LOCTEXT("SlotPack", "BACKPACK"), PS->Inventory.Backpack.IsValid() ? &PS->Inventory.Backpack : nullptr, [this]() { Controller->ServerUnequipBackpack(); });

	// Details of the selected item.
	const FLOItemInstance* Item = PS->Inventory.Find(Selected);
	const FLOItemRow* Row = Item ? ULOGameSettings::FindItem(Item->ItemId) : nullptr;
	Info->AddSlot().AutoHeight().Padding(0, 0, 0, 8)[MakeMenuText(Row ? Row->DisplayName : LOCTEXT("InfoNone", "NO ITEM"), 20)];
	if (Row)
	{
		const FGuid Id = Selected;
		Info->AddSlot().AutoHeight().Padding(0, 0, 0, 10)[SNew(SBorder).BorderImage(White()).BorderBackgroundColor(ULOGameSettings::GetTierColor(Row->Tier)).Padding(10.f)
			[MakeMenuText(FText::FromString((Row->Tier > 0 ? FString::Printf(TEXT("TIER %d%s\n"), Row->Tier, Row->Mark > 0 ? *FString::Printf(TEXT("   MARK %d"), Row->Mark) : TEXT("")) : FString()) + Describe(*Row)), 11)]];
		if (Row->Slot != ELOGearSlot::None && !Item->bEquipped)
		{
			Info->AddSlot().AutoHeight().Padding(0, 3)[MakeButton(LOCTEXT("EquipGear", "Equip"), [this, Id]() { Controller->ServerEquipGear(Id, true); })];
		}
		if (Item->ItemId == TEXT("MedKit") || Item->ItemId == TEXT("PlateSet") || Item->ItemId == TEXT("Rations"))
		{
			Info->AddSlot().AutoHeight().Padding(0, 3)[MakeButton(LOCTEXT("Use", "Use"), [this, Id]() { Controller->ServerUseItem(Id); })];
		}
		if (Row->BackpackRows > 0 && !PS->Inventory.Backpack.IsValid())
		{
			Info->AddSlot().AutoHeight().Padding(0, 3)[MakeButton(LOCTEXT("Equip", "Wear pack"), [this, Id]() { Controller->ServerEquipBackpack(Id); })];
		}
		if (!Item->bEquipped)
		{
			const FIntPoint Pos = Item->Pos;
			const bool bRotate = !Item->bRotated;
			Info->AddSlot().AutoHeight().Padding(0, 3)[MakeButton(LOCTEXT("Rotate", "Rotate"), [this, Id, Pos, bRotate]() { Controller->ServerMoveItem(Id, Pos, bRotate); bSelectedRotated = bRotate; })];
		}
		if (!Item->bEquipped && !Item->bFactionIssue)
		{
			// Into a bag at your feet; anyone can take it from there, and secured goods turn contested.
			Info->AddSlot().AutoHeight().Padding(0, 3)[MakeButton(LOCTEXT("Drop", "Drop"), [this, Id]() { Controller->ServerDropItem(Id); Selected.Invalidate(); })];
		}
	}
	Info->AddSlot().AutoHeight().Padding(0, 14, 0, 0)[MakeButton(LOCTEXT("Close", "Close"), [this]() { Controller->SetPage(ELOMenuPage::None); })];
}

// ---------------------------------------------------------------- Unlock board

void SLOMenu::BuildUnlocks(TSharedRef<SVerticalBox> Root)
{
	const ALOPlayerState* PS = Controller->GetPlayerState<ALOPlayerState>();
	BuildTabs(Root);
	const TArray<FName> Ids = ULOGameSettings::GetUnlockIds();
	TArray<FName> Branches;
	for (const FName& Id : Ids)
	{
		Branches.AddUnique(ULOGameSettings::FindUnlock(Id)->Branch);
	}
	if (!Branches.Contains(Branch) && !Branches.IsEmpty())
	{
		Branch = Branches[0];
	}
	TSharedRef<SVerticalBox> Left = SNew(SVerticalBox);
	TSharedRef<SVerticalBox> Right = SNew(SVerticalBox);
	TSharedRef<SConstraintCanvas> Board = SNew(SConstraintCanvas);
	// Five columns fit the 860 wide view without scrolling sideways.
	constexpr float CardW = 150.f, CardH = 74.f, StepX = 168.f, StepY = 112.f;
	float BoardW = 760.f, BoardH = 520.f;

	Left->AddSlot().AutoHeight().Padding(0, 0, 0, 6)[LOStyle::PageTitle(LOCTEXT("BoardTitle", "Logistics"), LOCTEXT("BoardKick", "Supply lines"), 30)];
	Left->AddSlot().AutoHeight().Padding(0, 2, 0, 12)[MakeMenuText(LOCTEXT("BoardHelp", "Pay once to open a supply line. Then every copy has its own price at the Black Market."), 10, DimText)];
	for (const FName& Name : Branches)
	{
		int32 Open = 0, All = 0;
		for (const FName& Id : Ids)
		{
			if (ULOGameSettings::FindUnlock(Id)->Branch == Name)
			{
				++All;
				Open += PS->Unlocks.Contains(Id);
			}
		}
		const bool bHere = Name == Branch;
		Left->AddSlot().AutoHeight().Padding(0, 0, 0, 6)
		[
			SNew(SButton).IsFocusable(false).ButtonStyle(&GetMenuButtonStyle()).ContentPadding(FMargin(14.f, 12.f)).ButtonColorAndOpacity(bHere ? Amber : FLinearColor(0.06f, 0.065f, 0.07f))
			.OnClicked_Lambda([this, Name]() { Branch = Name; SelectedUnlock = NAME_None; Rebuild(); return FReply::Handled(); })
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().FillWidth(1.f)[MakeMenuText(FText::FromString(Name.ToString().ToUpper()), 15, bHere ? FLinearColor(0.02f, 0.02f, 0.02f) : FLinearColor::White)]
				+ SHorizontalBox::Slot().AutoWidth()[MakeMenuText(FText::FromString(FString::Printf(TEXT("%d/%d"), Open, All)), 12, bHere ? FLinearColor(0.02f, 0.02f, 0.02f) : DimText)]
			]
		];
	}
	Left->AddSlot().AutoHeight().Padding(0, 14, 0, 0)[MakeMenuText(FText::Format(LOCTEXT("BoardYou", "Home district: tier {0}\nExtractions: {1}"), PS->HomeTier, PS->CompletedExtractions), 11, DimText)];
	Left->AddSlot().AutoHeight().Padding(0, 18, 0, 0)[MakeButton(LOCTEXT("Close", "Close"), [this]() { Controller->SetPage(ELOMenuPage::None); })];

	auto Put = [&Board](FVector2D At, FVector2D Size, TSharedRef<SWidget> Widget)
	{
		Board->AddSlot().Anchors(FAnchors(0.f)).Alignment(FVector2D::ZeroVector).Offset(FMargin(At.X, At.Y, Size.X, Size.Y))[Widget];
	};
	auto CardAt = [&](const FLOUnlockRow& Row) { return FVector2D(Row.Cell.X * StepX + 10.f, Row.Cell.Y * StepY + 10.f); };
	// Strings first, so the cards lie on top of them.
	for (const FName& Id : Ids)
	{
		const FLOUnlockRow& Row = *ULOGameSettings::FindUnlock(Id);
		if (Row.Branch != Branch)
		{
			continue;
		}
		BoardW = FMath::Max(BoardW, Row.Cell.X * StepX + CardW + 20.f);
		BoardH = FMath::Max(BoardH, Row.Cell.Y * StepY + CardH + 20.f);
		for (const FName& Need : Row.Requires)
		{
			const FLOUnlockRow* From = ULOGameSettings::FindUnlock(Need);
			if (!From || From->Branch != Branch)
			{
				continue;
			}
			const FVector2D A = CardAt(*From) + FVector2D(CardW * 0.5f, CardH);
			const FVector2D B = CardAt(Row) + FVector2D(CardW * 0.5f, 0.f);
			const FLinearColor Color = PS->Unlocks.Contains(Need) ? Amber : FLinearColor(0.12f, 0.13f, 0.14f);
			const float Mid = B.Y - 18.f;
			auto Bar = [&](FVector2D P, FVector2D Q) { Put(FVector2D(FMath::Min(P.X, Q.X) - 1.5f, FMath::Min(P.Y, Q.Y) - 1.5f), FVector2D(FMath::Abs(P.X - Q.X) + 3.f, FMath::Abs(P.Y - Q.Y) + 3.f), SNew(SImage).Image(White()).ColorAndOpacity(Color)); };
			Bar(A, FVector2D(A.X, Mid));
			Bar(FVector2D(A.X, Mid), FVector2D(B.X, Mid));
			Bar(FVector2D(B.X, Mid), B);
		}
	}
	for (const FName& Id : Ids)
	{
		const FLOUnlockRow& Row = *ULOGameSettings::FindUnlock(Id);
		if (Row.Branch != Branch)
		{
			continue;
		}
		const FLOItemRow* Item = ULOGameSettings::FindItem(Row.ItemId);
		const bool bOpen = PS->Unlocks.Contains(Id);
		FString Why;
		const bool bCan = LOSettlement::CanResearch(Id, PS->Unlocks, PS->Currency, PS->HomeTier, PS->CompletedExtractions, Why);
		const FLinearColor Base = ULOGameSettings::GetTierColor(Item ? Item->Tier : FMath::Max(1, Row.District));
		const FName Shown = UnlockPictureItem(Row);
		const FSlateBrush* Picture = LOStyle::ItemPicture(Shown);
		Put(CardAt(Row), FVector2D(CardW, CardH),
			SNew(SBorder).BorderImage(White()).Padding(2.f).BorderBackgroundColor(Id == SelectedUnlock ? FLinearColor::White : bOpen ? Amber : FLinearColor(0.1f, 0.11f, 0.12f))
			[
				SNew(SButton).IsFocusable(false).ButtonStyle(&GetMenuButtonStyle()).ContentPadding(FMargin(9.f, 6.f, 4.f, 6.f)).ButtonColorAndOpacity(bOpen ? Base : bCan ? Base * 0.6f : FLinearColor(0.022f, 0.024f, 0.027f))
				.OnClicked_Lambda([this, Id]() { SelectedUnlock = Id; Rebuild(); return FReply::Handled(); })
				[
					SNew(SOverlay)
					// The item's picture (its icon if it has none) sits at the right, under the text; locked lines show it dimmed.
					+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Center)
					[
						SNew(SBox).WidthOverride(58.f).HeightOverride(58.f)
						[
							SNew(SScaleBox).Stretch(EStretch::ScaleToFit)
							[
								SNew(SImage).Image(Picture ? Picture : LOStyle::Icon(LOStyle::ItemIcon(Shown)))
								.ColorAndOpacity(FLinearColor(1.f, 1.f, 1.f, bOpen || bCan ? (Picture ? 1.f : 0.8f) : 0.4f))
							]
						]
					]
					+ SOverlay::Slot()
					[
						SNew(SVerticalBox)
						+ SVerticalBox::Slot().FillHeight(1.f)[MakeMenuText(Row.DisplayName, 12, bOpen || bCan ? FLinearColor::White : FLinearColor(0.42f, 0.43f, 0.45f))]
						+ SVerticalBox::Slot().AutoHeight()[MakeMenuText(bOpen ? LOCTEXT("CardOpen", "UNLOCKED") : FText::Format(LOCTEXT("CardCost", "{0} scrip"), FText::AsNumber(Row.Cost)), 10, bOpen ? Amber : bCan ? FLinearColor(0.75f, 1.f, 0.7f) : FLinearColor(0.5f, 0.26f, 0.2f))]
					]
				]
			]);
	}

	const FLOUnlockRow* Row = SelectedUnlock.IsNone() ? nullptr : ULOGameSettings::FindUnlock(SelectedUnlock);
	Right->AddSlot().AutoHeight().Padding(0, 0, 0, 8)[MakeMenuText(Row ? Row->DisplayName : LOCTEXT("PickCard", "PICK A CARD"), 20)];
	if (Row)
	{
		const FName Id = SelectedUnlock;
		const FLOItemRow* Item = ULOGameSettings::FindItem(Row->ItemId);
		FString Text = Item ? Describe(*Item) : FString();
		if (const FLOVehicleRow* Car = Row->VehicleId.IsNone() ? nullptr : ULOGameSettings::FindVehicle(Row->VehicleId))
		{
			Text = FString::Printf(TEXT("%d km/h\nHull %d\n%d seats\nTrunk %d x %d, %d %s\n%s scrip at a motor pool"), FMath::RoundToInt(Car->MaxSpeed * 0.036f), FMath::RoundToInt(Car->Health), Car->Seats, Car->TrunkSize.X, Car->TrunkSize.Y, Car->CargoCases, Car->CargoCases == 1 ? TEXT("case") : TEXT("cases"),*FText::AsNumber(Car->Price).ToString());
		}
		if (const FLORecipe* Recipe = Row->RecipeId.IsNone() ? nullptr : ULOGameSettings::FindRecipe(Row->RecipeId))
		{
			Text = FString::Printf(TEXT("Workshop level %d\nMakes %s x%d\nfrom"), Recipe->WorkshopLevel, *GetItemName(Recipe->OutputId).ToString(), Recipe->OutputQuantity);
			for (const FLOLootEntry& Input : Recipe->Inputs)
			{
				Text += FString::Printf(TEXT("\n  %s x%d"), *GetItemName(Input.ItemId).ToString(), Input.MinQuantity);
			}
		}
		if (const FSlateBrush* Picture = LOStyle::ItemPicture(UnlockPictureItem(*Row)))
		{
			Right->AddSlot().AutoHeight().HAlign(HAlign_Center).Padding(0, 0, 0, 8)
			[
				SNew(SBox).WidthOverride(150.f).HeightOverride(150.f)[SNew(SScaleBox).Stretch(EStretch::ScaleToFit)[SNew(SImage).Image(Picture)]]
			];
		}
		Right->AddSlot().AutoHeight().Padding(0, 0, 0, 10)[SNew(SBorder).BorderImage(White()).BorderBackgroundColor(ULOGameSettings::GetTierColor(Item ? Item->Tier : FMath::Max(1, Row->District))).Padding(10.f)[MakeMenuText(FText::FromString(Text), 11)]];
		if (!PS->Unlocks.Contains(Id))
		{
			FString Why;
			if (LOSettlement::CanResearch(Id, PS->Unlocks, PS->Currency, PS->HomeTier, PS->CompletedExtractions, Why))
			{
				Right->AddSlot().AutoHeight().Padding(0, 3)[MakeButton(FText::Format(LOCTEXT("DoUnlock", "Unlock for {0}"), FText::AsNumber(Row->Cost)), [this, Id]() { Controller->ServerResearch(Id); })];
				Right->AddSlot().AutoHeight().Padding(0, 4)[MakeMenuText(LOCTEXT("UnlockPlace", "At the board terminal in the safe area, or at a base you can use."), 10, DimText)];
			}
			else
			{
				Right->AddSlot().AutoHeight().Padding(0, 4)[MakeMenuText(FText::FromString(Why), 12, FLinearColor(1.f, 0.5f, 0.35f))];
			}
		}
		else if (Item && Row->Price > 0)
		{
			// At a house with an Armoury or Quartermaster nearby the price drops (the server works it out the same way).
			const APawn* Pawn = Controller->GetPawn();
			const ALOPlot* Home = PS->ViewedPlot && PS->bPlotUsable && Pawn && FVector::Dist(Pawn->GetActorLocation(), PS->ViewedPlot->GetActorLocation()) < 2000.0 ? PS->ViewedPlot.Get() : nullptr;
			const float Rate = Home ? LOInfra::GearRate(Home->InfraMask, Row->ItemId) : 1.f;
			Right->AddSlot().AutoHeight().Padding(0, 3)[MakeButton(FText::Format(LOCTEXT("BuyCopy", "Buy {0} for {1}"), Row->Quantity, FText::AsNumber(LOSettlement::GetGearPrice(*Row, false, Rate))), [this, Id]() { Controller->ServerBuyGear(FGuid::NewGuid(), Id); })];
			if (Rate < 1.f)
			{
				Right->AddSlot().AutoHeight().Padding(0, 2)[MakeMenuText(FText::Format(LOCTEXT("InfraCut", "{0} nearby: 15% off here."), LOInfra::Name(LOInfra::IsArms(Row->ItemId) ? ELOInfraKind::Armoury : ELOInfraKind::Quartermaster)), 10, FLinearColor(0.55f, 1.f, 0.5f))];
			}
		}
	}
	Root->AddSlot().AutoHeight()
	[
		SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth().Padding(0, 0, 22, 0)[SNew(SBox).WidthOverride(220.f)[Left]]
		+ SHorizontalBox::Slot().AutoWidth().Padding(0, 0, 22, 0)
		[
			SNew(SBorder).BorderImage(White()).BorderBackgroundColor(FLinearColor(0.02f, 0.021f, 0.024f)).Padding(0.f)
			[
				SNew(SBox).WidthOverride(860.f).HeightOverride(600.f)
				[
					SNew(SScrollBox).Orientation(Orient_Vertical)
					+ SScrollBox::Slot()[SNew(SScrollBox).Orientation(Orient_Horizontal) + SScrollBox::Slot()[SNew(SBox).WidthOverride(BoardW).HeightOverride(BoardH)[Board]]]
				]
			]
		]
		+ SHorizontalBox::Slot().AutoWidth()[SNew(SBox).WidthOverride(230.f)[Right]]
	];
}

// ---------------------------------------------------------------- City shop

void SLOMenu::BuildOutfitter(TSharedRef<SVerticalBox> Root)
{
	// The Black Market: Gear, Vehicles and Construction tabs, a tile wall on the left and the picked item on the right.
	const ALOPlayerState* PS = Controller->GetPlayerState<ALOPlayerState>();
	const int32 Cap = ULOGameSettings::Get().CityShopTier;
	TSharedRef<SHorizontalBox> Head = SNew(SHorizontalBox);
	Root->AddSlot().AutoHeight().Padding(0, 0, 0, 14)[Head];
	Head->AddSlot().AutoWidth().VAlign(VAlign_Bottom).Padding(0, 0, 30, 0)[LOStyle::PageTitle(LOCTEXT("OutfitTitle", "Black Market"), LOCTEXT("OutfitKick", "No questions. City prices."))];
	struct FTab { FName Id; FText Label; FName Icon; };
	const FTab Tabs[] = { { "Gear", LOCTEXT("MkGear", "Gear"), "Rifle" }, { "Vehicles", LOCTEXT("MkCars", "Vehicles"), "Vehicle" }, { "Construction", LOCTEXT("MkBuild", "Construction"), "House" } };
	for (const FTab& Tab : Tabs)
	{
		const FName Id = Tab.Id;
		Head->AddSlot().AutoWidth().VAlign(VAlign_Bottom).Padding(0, 0, 6, 4)[LOStyle::SlantButton(Tab.Label, [this, Id]() { MarketTab = Id; MarketPick = NAME_None; Rebuild(); }, MarketTab == Id, 17, Tab.Icon)];
	}
	Head->AddSlot().FillWidth(1.f).HAlign(HAlign_Right).VAlign(VAlign_Bottom).Padding(0, 0, 0, 4)[LOStyle::Chip("Cash", FText::Format(LOCTEXT("MkMoney", "${0}"), FText::AsNumber(PS->Currency)), LOStyle::Money)];

	TSharedRef<SScrollBox> List = SNew(SScrollBox);
	TSharedRef<SVerticalBox> Info = SNew(SVerticalBox);
	Root->AddSlot().AutoHeight()
	[
		SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth()[SNew(SBox).WidthOverride(760.f).HeightOverride(540.f)[List]]
		+ SHorizontalBox::Slot().AutoWidth().Padding(20, 0, 0, 0)[SNew(SBox).WidthOverride(300.f)[LOStyle::Card(Info, FLinearColor(-1, -1, -1), 16.f)]]
	];

	if (MarketTab == TEXT("Gear"))
	{
		for (int32 Tier = 0; Tier <= 4; ++Tier)
		{
			TSharedRef<SWrapBox> Cards = SNew(SWrapBox).UseAllottedSize(true).InnerSlotPadding(FVector2D(6, 6));
			int32 Count = 0;
			for (const FName& Id : ULOGameSettings::GetUnlockIds())
			{
				const FLOUnlockRow& Row = *ULOGameSettings::FindUnlock(Id);
				const FLOItemRow* Item = ULOGameSettings::FindItem(Row.ItemId);
				if (!Item || Row.Price <= 0 || Item->Tier != Tier)
				{
					continue;
				}
				++Count;
				const bool bSold = Tier <= Cap;
				Cards->AddSlot()[SNew(SBox).IsEnabled(bSold).RenderOpacity(bSold ? 1.f : 0.4f)
					[LOStyle::ItemTile(Row.ItemId, Row.DisplayName, Row.Quantity > 1 ? FText::Format(LOCTEXT("TileQty", "x{0}"), Row.Quantity) : FText::GetEmpty(), LOStyle::Rarity(Tier), 92.f,
						[this, Id]() { MarketPick = Id; Rebuild(); }, MarketPick == Id)]];
			}
			if (Count > 0)
			{
				List->AddSlot().Padding(0, 8, 0, 6)
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, 8, 0)[SNew(SBox).WidthOverride(6.f).HeightOverride(20.f)[SNew(SImage).Image(White()).ColorAndOpacity(LOStyle::Rarity(Tier))]]
					+ SHorizontalBox::Slot().AutoWidth()[LOStyle::HeadingText(Tier == 0 ? LOCTEXT("TierSupplies", "Supplies") : FText::Format(LOCTEXT("TierHead", "Tier {0}"), Tier), 20, LOStyle::Text)]
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(10, 0)[LOStyle::Label(Tier > Cap ? LOCTEXT("TierNot", "not sold in the city") : FText::GetEmpty(), 10, LOStyle::Dim)]
				];
				List->AddSlot()[Cards];
			}
		}
		const FLOUnlockRow* Row = MarketPick.IsNone() ? nullptr : ULOGameSettings::FindUnlock(MarketPick);
		const FLOItemRow* Item = Row ? ULOGameSettings::FindItem(Row->ItemId) : nullptr;
		if (Row && Item)
		{
			const FName Id = MarketPick;
			const int32 Price = LOSettlement::GetGearPrice(*Row, true);
			Info->AddSlot().AutoHeight().HAlign(HAlign_Center).Padding(0, 0, 0, 10)[LOStyle::ItemTile(Row->ItemId, FText::GetEmpty(), FText::GetEmpty(), LOStyle::Rarity(Item->Tier), 140.f, nullptr)];
			Info->AddSlot().AutoHeight()[LOStyle::HeadingText(Row->DisplayName, 22, LOStyle::Text)];
			Info->AddSlot().AutoHeight().Padding(0, 6, 0, 10)[LOStyle::Label(FText::FromString(Describe(*Item) + (Item->Breaching > 0 ? FString::Printf(TEXT("\nBreaching %d (used up)"), Item->Breaching) : FString())), 11, LOStyle::Dim)];
			Info->AddSlot().AutoHeight().Padding(0, 0, 0, 10)[LOStyle::HeadingText(FText::Format(LOCTEXT("MkPrice", "Price ~ ${0}"), FText::AsNumber(Price)), 20, Price <= PS->Currency ? LOStyle::Money : LOStyle::Danger)];
			Info->AddSlot().AutoHeight()[LOStyle::BigButton(LOCTEXT("MkBuy", "Buy"), [this, Id]() { Controller->ServerBuyGear(FGuid::NewGuid(), Id); })];
		}
		else
		{
			Info->AddSlot().AutoHeight()[LOStyle::HeadingText(LOCTEXT("MkPick", "Pick an item"), 22, LOStyle::Dim)];
			Info->AddSlot().AutoHeight().Padding(0, 6)[LOStyle::Label(LOCTEXT("MkPickHelp", "Rarity runs grey, green, blue, purple, gold. Higher tiers come through LOGISTICS."), 11, LOStyle::Dim)];
		}
	}
	else if (MarketTab == TEXT("Vehicles"))
	{
		for (const FName& Id : ULOGameSettings::GetUnlockIds())
		{
			const FLOUnlockRow& Row = *ULOGameSettings::FindUnlock(Id);
			const FLOVehicleRow* Car = Row.VehicleId.IsNone() ? nullptr : ULOGameSettings::FindVehicle(Row.VehicleId);
			if (!Car)
			{
				continue;
			}
			const bool bOwned = PS->Vehicles.Contains(Row.VehicleId);
			const bool bOpen = PS->Unlocks.Contains(Id);
			List->AddSlot().Padding(0, 0, 0, 6)
			[
				LOStyle::Card(SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, 16, 0)[SNew(SBox).WidthOverride(70.f).HeightOverride(70.f)[SNew(SImage).Image(LOStyle::Icon("Vehicle")).ColorAndOpacity(bOpen ? LOStyle::Accent : LOStyle::Dim)]]
					+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
					[
						SNew(SVerticalBox)
						+ SVerticalBox::Slot().AutoHeight()[LOStyle::HeadingText(Row.DisplayName, 22, LOStyle::Text)]
						+ SVerticalBox::Slot().AutoHeight()[LOStyle::Label(FText::FromString(FString::Printf(TEXT("%d km/h   //   hull %d   //   %d seats   //   trunk %d x %d, %d %s"), FMath::RoundToInt(Car->MaxSpeed * 0.036f), FMath::RoundToInt(Car->Health), Car->Seats, Car->TrunkSize.X, Car->TrunkSize.Y, Car->CargoCases, Car->CargoCases == 1 ? TEXT("case") : TEXT("cases"))), 11, LOStyle::Dim)]
					]
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[LOStyle::HeadingText(bOwned ? LOCTEXT("CarOwned", "In your garage") : bOpen ? FText::Format(LOCTEXT("CarPrice", "${0} at a motor pool"), FText::AsNumber(Car->Price)) : LOCTEXT("CarLocked", "Locked - Logistics"), 16, bOwned ? LOStyle::Money : bOpen ? LOStyle::Accent : LOStyle::Dim)],
					FLinearColor(-1, -1, -1), 12.f)
			];
		}
		Info->AddSlot().AutoHeight()[LOStyle::HeadingText(LOCTEXT("CarHead", "Vehicles"), 22, LOStyle::Text)];
		Info->AddSlot().AutoHeight().Padding(0, 6)[LOStyle::Label(LOCTEXT("CarHelp", "Open a vehicle line in LOGISTICS, then buy or summon it at a motor pool or your house key locker. Keys live in the locker."), 11, LOStyle::Dim)];
	}
	else
	{
		struct FBuild { FText Name; FText Text; FName Icon; int32 Tier; };
		const FBuild Builds[] = {
			{ LOCTEXT("BdDeed", "Land title"), LOCTEXT("BdDeedT", "Carry it to a free plot and rent it at the sign. Moves are free inside one district; a new district needs a new title."), "Map", 1 },
			{ LOCTEXT("BdDoor", "Door and fence upgrades"), LOCTEXT("BdDoorT", "Raise your door's defence. T1 HESCO and sandbags, T2 wire gate with barbed wire, T3 concrete wall with razor wire."), "Fence", 2 },
			{ LOCTEXT("BdStore", "Storage racks and crates"), LOCTEXT("BdStoreT", "More rows in the house storage. Cargo racks and furniture slots grow with the house tier."), "Grid", 2 },
			{ LOCTEXT("BdBench", "Cargo workbench"), LOCTEXT("BdBenchT", "Crack cargo cases for more than they sell for. Each level cracks 35% faster and holds two more jobs."), "Wrench", 3 },
			{ LOCTEXT("BdWash", "Laundering machines"), LOCTEXT("BdWashT", "Counting machines on the laundering desk. T1 +35%, T2 +100%, T3 +300%."), "Washer", 3 },
			{ LOCTEXT("BdBoard", "Operation Board"), LOCTEXT("BdBoardT", "In every house. Tracks lifetime feats toward the biggest job; each step pays a permanent cosmetic and Infamy, kept through wipes."), "Board", 1 } };
		for (const FBuild& Build : Builds)
		{
			List->AddSlot().Padding(0, 0, 0, 6)
			[
				LOStyle::Card(SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, 16, 0)[LOStyle::ItemTile(NAME_None, FText::GetEmpty(), FText::GetEmpty(), LOStyle::Rarity(Build.Tier), 64.f, nullptr)]
					+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
					[
						SNew(SVerticalBox)
						+ SVerticalBox::Slot().AutoHeight()[LOStyle::HeadingText(Build.Name, 20, LOStyle::Text)]
						+ SVerticalBox::Slot().AutoHeight()[LOStyle::Label(Build.Text, 11, LOStyle::Dim)]
					]
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(10, 0, 0, 0)[SNew(SBox).WidthOverride(34.f).HeightOverride(34.f)[SNew(SImage).Image(LOStyle::Icon(Build.Icon)).ColorAndOpacity(LOStyle::Accent)]],
					FLinearColor(-1, -1, -1), 12.f)
			];
		}
		Info->AddSlot().AutoHeight()[LOStyle::HeadingText(LOCTEXT("BdHead", "Construction"), 22, LOStyle::Text)];
		Info->AddSlot().AutoHeight().Padding(0, 6)[LOStyle::Label(LOCTEXT("BdHelp", "House upgrades are built at your plot's build table. This list shows what each one does."), 11, LOStyle::Dim)];
	}
	Root->AddSlot().AutoHeight().Padding(0, 12, 0, 0)[MakeButton(LOCTEXT("Leave", "Leave"), [this]() { Controller->SetPage(ELOMenuPage::None); })];
}
// ---------------------------------------------------------------- Codex

void SLOMenu::BuildCodex(TSharedRef<SVerticalBox> Root)
{
	// Everything explained in one place: EFFECTS (states you can be in) and TIPS (how things work).
	const ALOPlayerState* PS = Controller->GetPlayerState<ALOPlayerState>();
	struct FEntry { FName Icon; FText Title; FText Body; bool bActive; };
	const bool bSettler = PS->PlayerRole == ELOPlayerRole::Settler, bRaider = PS->PlayerRole == ELOPlayerRole::Raider, bCop = PS->PlayerRole == ELOPlayerRole::Bluefor;
	const TArray<FEntry> Effects = {
		{ "House", LOCTEXT("CxSettler", "Settler"), LOCTEXT("CxSettlerB", "The quiet side. Settlers keep what they carry when they go down on safe ground, heal for free and can buy, build and trade. Put on a mask and you stop being one."), bSettler },
		{ "Badge", LOCTEXT("CxBluefor", "BLUEFOR"), LOCTEXT("CxBlueforB", "Military police on a shift. Issued kit only, a salary paid at the end of the shift, and every arrest and recovered item counts. Report for duty at a BLUEFOR post."), bCop },
		{ "Mask", LOCTEXT("CxRaider", "Raider"), LOCTEXT("CxRaiderB", "Masked and armed. Raiders can rob jobs, breach houses and sell hot goods to the Fence. Everything you carry is contested until you get it out."), bRaider },
		{ "Skull", LOCTEXT("CxWanted", "Wanted"), LOCTEXT("CxWantedB", "Heat rises with every job and shot. At high heat BLUEFOR can track you on the map. It cools down when you lie low."), PS->Heat >= 0.5f },
		{ "Flag", LOCTEXT("CxSafe", "Safe ground"), LOCTEXT("CxSafeB", "Nobody can fight here. Weapons stay quiet and the market only buys from the masked."), false },
		{ "Surrender", LOCTEXT("CxSurrender", "Hands up"), LOCTEXT("CxSurrenderB", "Press G to raise your hands. A voluntary surrender keeps your Infamy and shortens the holding cell."), false },
		{ "Handcuffs", LOCTEXT("CxCell", "Holding cell"), LOCTEXT("CxCellB", "Arrested Raiders wait out their time in the cell. What they carried goes to evidence."), PS->CellSeconds > 0 },
		{ "Vehicle", LOCTEXT("CxReckless", "Reckless driving"), LOCTEXT("CxRecklessB", "Running people down earns offences. Too many and you are treated as hostile."), PS->Offences > 0 },
		{ "Infamy", LOCTEXT("CxInfamy", "Infamy"), LOCTEXT("CxInfamyB", "Criminal reputation. It survives a wipe and a voluntary surrender, and buys tattoos and masks from the man at intake."), false } };
	const TArray<FEntry> Tips = {
		{ "Map", LOCTEXT("TxPlot", "Land title"), LOCTEXT("TxPlotB", "Buy a land title, carry it to a free plot and rent it at the sign. Moving inside one district is free; a new district needs a new title. T1 plots are tents, T2 sheds, T3 bunker houses."), false },
		{ "Fence", LOCTEXT("TxFence", "Fences and doors"), LOCTEXT("TxFenceB", "T1: HESCO and sandbags, anyone can jump them. T2: wire gate with barbed wire that cuts climbers. T3: concrete wall with razor wire, no way over. The door level is its defence against breaching."), false },
		{ "Vehicle", LOCTEXT("TxKeys", "Vehicle papers and the key box"), LOCTEXT("TxKeysB", "A bought vehicle comes with its papers. File them in your garage key box and anyone who may use the house can take that vehicle out. The Yard Runner is always free to rent. Retrieve brings your vehicle home from anywhere, but whatever is in its trunk is left on the ground where it stood."), false },
		{ "Cell", LOCTEXT("TxFuse", "Security fuses"), LOCTEXT("TxFuseB", "Fit fuses in your house security box to raise the door defence: T1 +1, T2 +2, T3 +3. The red fuse from gold key rooms adds +5, but only one fits a box. Tier 1 houses hold 2 fuses, tier 2 hold 3, tier 3 hold 4."), false },
		{ "Decoder", LOCTEXT("TxBreach", "Breaching"), LOCTEXT("TxBreachB", "Lock Decoder 1, Field Hack Tablet 2, Shaped Breaching Charge 3. Carry enough breaching to match the door's defence; the tools are used up."), false },
		{ "Key", LOCTEXT("TxKeys", "Keys and safes"), LOCTEXT("TxKeysB", "Green Storeroom Keys open basic rooms. Purple Strongroom Keys open rooms of safes that need a Yard Drill. Gold Vault Keys open the best rooms. A key stays in its lock."), false },
		{ "Crate", LOCTEXT("TxCargo", "Cargo"), LOCTEXT("TxCargoB", "Cargo cases sell sealed, or crack them on your house workbench for more. Each workbench level cracks 35% faster and holds two more jobs."), false },
		{ "Cash", LOCTEXT("TxSell", "Selling"), LOCTEXT("TxSellB", "Clean goods sell at the market. Hot goods go to the Fence, who pays more the more you are wanted. Sell points move every server."), false },
		{ "Washer", LOCTEXT("TxLaunder", "Laundering"), LOCTEXT("TxLaunderB", "Dirty cash goes into the house laundering desk. Each counting machine speeds it up. Clean money moves to your bank account and comes out at ATMs."), false },
		{ "Crate", LOCTEXT("TxLogistics", "Logistics"), LOCTEXT("TxLogisticsB", "Open supply lines once with money. After that every copy has its own price at the Black Market. Some lines need a district tier, runs or Infamy."), false },
		{ "Badge", LOCTEXT("TxDuty", "Police duty"), LOCTEXT("TxDutyB", "Report for duty at a BLUEFOR post. Pick a rank with a ticket, keep the city calm, block the escape bridges with barriers, and collect your salary at the end."), false },
		{ "Deploy", LOCTEXT("TxLeave", "Leaving the city"), LOCTEXT("TxLeaveB", "The bridges are the way out. Cross the line to reach the state map; BLUEFOR may have them blocked."), false },
		{ "Party", LOCTEXT("TxParty", "Party and clan"), LOCTEXT("TxPartyB", "Press P to invite by name. Party members show on the map and share house access if you allow it."), false } };
	const TArray<FEntry>& List = bCodexTips ? Tips : Effects;
	CodexPick = FMath::Clamp(CodexPick, 0, List.Num() - 1);

	BuildTabs(Root);
	TSharedRef<SHorizontalBox> Switch = SNew(SHorizontalBox);
	Switch->AddSlot().AutoWidth().Padding(0, 0, 6, 0)[LOStyle::SlantButton(LOCTEXT("CxEffects", "Effects"), [this]() { bCodexTips = false; CodexPick = 0; Rebuild(); }, !bCodexTips, 18)];
	Switch->AddSlot().AutoWidth()[LOStyle::SlantButton(LOCTEXT("CxTips", "Tips"), [this]() { bCodexTips = true; CodexPick = 0; Rebuild(); }, bCodexTips, 18)];
	Root->AddSlot().AutoHeight().Padding(0, 0, 0, 6)[LOStyle::PageTitle(LOCTEXT("CxTitle", "Codex"))];
	Root->AddSlot().AutoHeight().Padding(0, 0, 0, 14)[Switch];

	TSharedRef<SVerticalBox> Rows = SNew(SVerticalBox);
	for (int32 Index = 0; Index < List.Num(); ++Index)
	{
		const bool bHere = Index == CodexPick;
		Rows->AddSlot().AutoHeight().Padding(0, 0, 0, 4)
		[
			SNew(SBorder).BorderImage(White()).BorderBackgroundColor(bHere ? FLinearColor(0.75f, 0.85f, 0.2f) : FLinearColor::Transparent).Padding(2.f)
			[
				SNew(SButton).IsFocusable(false).ButtonStyle(&LOStyle::ButtonStyle()).ContentPadding(FMargin(12, 8)).ButtonColorAndOpacity(FLinearColor(0.035f, 0.04f, 0.028f))
				.OnClicked_Lambda([this, Index]() { CodexPick = Index; Rebuild(); return FReply::Handled(); })
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, 12, 0)[SNew(SBox).WidthOverride(22.f).HeightOverride(22.f)[SNew(SImage).Image(LOStyle::Icon(List[Index].Icon)).ColorAndOpacity(LOStyle::Text)]]
					+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)[SNew(STextBlock).Text(List[Index].Title).Font(LOStyle::Body(13)).ColorAndOpacity(LOStyle::Text)]
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[SNew(STextBlock).Visibility(List[Index].bActive ? EVisibility::Visible : EVisibility::Collapsed).Text(LOCTEXT("CxActive", "Active")).Font(LOStyle::Heading(14)).ColorAndOpacity(FLinearColor(1.f, 0.15f, 0.35f))]
				]
			]
		];
	}
	const FEntry& Pick = List[CodexPick];
	TSharedRef<SHorizontalBox> Pictures = SNew(SHorizontalBox);
	const FName Extra[] = { Pick.Icon, bCodexTips ? FName("Board") : FName("Person"), bCodexTips ? FName("Pin") : FName("Target") };
	for (int32 Index = 0; Index < 3; ++Index)
	{
		Pictures->AddSlot().AutoWidth().Padding(0, 0, 8, 0)
		[
			SNew(SBox).WidthOverride(200.f).HeightOverride(130.f)
			[
				SNew(SOverlay)
				+ SOverlay::Slot()[SNew(SImage).Image(LOStyle::Brush("Tile")).ColorAndOpacity(Index == 0 ? LOStyle::Olive * 3.f : FLinearColor(0.12f, 0.13f, 0.1f))]
				+ SOverlay::Slot()[SNew(SImage).Image(LOStyle::Brush("Camo")).ColorAndOpacity(FLinearColor(1, 1, 1, 0.06f))]
				+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)[SNew(SBox).WidthOverride(70.f).HeightOverride(70.f)[SNew(SImage).Image(LOStyle::Icon(Extra[Index])).ColorAndOpacity(FLinearColor(1, 1, 1, 0.85f))]]
			]
		];
	}
	Root->AddSlot().AutoHeight()
	[
		SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth()[SNew(SBox).WidthOverride(380.f).HeightOverride(520.f)[SNew(SScrollBox) + SScrollBox::Slot()[Rows]]]
		+ SHorizontalBox::Slot().AutoWidth().Padding(26, 0, 0, 0)
		[
			SNew(SBox).WidthOverride(640.f)
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 12)[SNew(STextBlock).Text(Pick.Title.ToUpper()).Font(LOStyle::Title(34)).ColorAndOpacity(LOStyle::Text)]
				+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 12)[Pictures]
				+ SVerticalBox::Slot().AutoHeight()[LOStyle::Card(LOStyle::Label(Pick.Body, 13, LOStyle::Text), FLinearColor(0.035f, 0.04f, 0.028f), 18.f)]
			]
		]
	];
}
#undef LOCTEXT_NAMESPACE

