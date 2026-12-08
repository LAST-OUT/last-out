#include "UI/SLOMenu.h"

#include "EngineUtils.h"
#include "Player/LOPlayerController.h"
#include "Player/LOPlayerState.h"
#include "Player/LOUserSettings.h"
#include "Styling/CoreStyle.h"
#include "UI/LOHUD.h"
#include "UI/LOSettingsPanel.h"
#include "UI/LOStyle.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/SLeafWidget.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/Layout/SConstraintCanvas.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"
#include "Profile/LOProfile.h"
#include "World/LOBase.h"
#include "World/LOCashPile.h"
#include "World/LOVehicle.h"
#include "World/LOShopCounter.h"
#include "World/LOWorldActors.h"

#define LOCTEXT_NAMESPACE "LastOut"

static constexpr float CellSize = 64.f;

TSharedRef<SWidget> MakeMenuText(const FText& Text, int32 Size, FLinearColor Color)
{
	// Headings are big, narrow and slanted. Page titles are heavier still. Everything else stays easy to read.
	if (Size >= 24)
	{
		return SNew(STextBlock).Text(Text.ToUpper()).Font(LOStyle::Title(Size + 4)).ColorAndOpacity(Color == FLinearColor::White ? LOStyle::Text : Color).AutoWrapText(true);
	}
	return SNew(STextBlock).Text(Size >= 18 ? Text.ToUpper() : Text).Font(Size >= 18 ? LOStyle::Heading(Size + 8) : LOStyle::Body(Size)).ColorAndOpacity(Color == FLinearColor::White ? LOStyle::Text : Color).AutoWrapText(true);
}

const FButtonStyle& GetMenuButtonStyle()
{
	return LOStyle::ButtonStyle();
}

void SLOMenu::Construct(const FArguments& Args)
{
	Controller = Args._Controller;
	SetVisibility(EVisibility::Collapsed);
}

TSharedRef<SWidget> SLOMenu::MakeButton(const FText& Label, TFunction<void()> Action)
{
	return SNew(SButton).ContentPadding(FMargin(18.f, 8.f)).IsFocusable(false).ButtonStyle(&GetMenuButtonStyle()).ButtonColorAndOpacity(FLinearColor(0.06f, 0.068f, 0.045f))
		.RenderTransform(FSlateRenderTransform(FShear2D(-0.18f, 0.f)))
		.OnClicked_Lambda([Action = MoveTemp(Action)]() { Action(); return FReply::Handled(); })
		[
			SNew(STextBlock).Text(Label.ToUpper()).Font(LOStyle::Heading(16)).ColorAndOpacity(LOStyle::Text)
		];
}

FString SLOMenu::MakeSignature() const
{
	const ALOPlayerState* PS = Controller.IsValid() ? Controller->GetPlayerState<ALOPlayerState>() : nullptr;
	if (!PS)
	{
		return FString();
	}
	FString Out = FString::Printf(TEXT("%d|%lld|%d|%d|%s"), int32(Controller->GetPage()), PS->Currency, PS->Inventory.Size.X, PS->Inventory.Size.Y, *PS->Inventory.Backpack.InstanceId.ToString());
	for (const FLOItemInstance& Item : PS->Inventory.Items)
	{
		Out += FString::Printf(TEXT("|%s%d,%d%d%d%d,%d"), *Item.InstanceId.ToString(), Item.Pos.X, Item.Pos.Y, Item.bRotated * 10 + Item.Quantity * 100, Item.bContested, Item.bEquipped, Item.Charge);
	}
	Out += FString::Printf(TEXT("|U%d,%d"), PS->Unlocks.Num(), PS->HomeTier);
	Out += FString::Printf(TEXT("|kit%d|pay%lld,%d"), PS->bStarterKitClaimed, PS->PendingSalary, PS->PendingSalaryItems);
	Out += FString::Printf(TEXT("|M%lld,%d,%lld,%lld,%d,%d"), PS->Bank, PS->bBankAccount, PS->WashDirty, PS->WashClean, PS->WashLevel, PS->ViewedPlot ? PS->ViewedPlot->LaunderLevel : -1);
	Out += FString::Printf(TEXT("|R%lld,%d,%lld,%d,%lld|S%d"), PS->Chips, PS->LastPocket, PS->LastReturned, PS->Spins, Controller->RouletteStake, PS->Style);
	Out += FString::Printf(TEXT("|W%s|K%lld,%d"), *PS->WornMask.ToString(), PS->Stash, PS->StashRows);
	for (const FName& Extra : PS->WornExtras)
	{
		Out += TEXT(",") + Extra.ToString();
	}
	Out += FString::Printf(TEXT("|B%d,%d|J%d,%d,%d,%d,%d,%lld"), PS->Cosmetics.Num(), PS->CompletedExtractions, PS->Blackjack.Round, PS->Blackjack.Player.Num(), PS->Blackjack.Dealer.Num(), PS->Blackjack.bDone, PS->Blackjack.Dealer.Num() > 1 ? PS->Blackjack.Dealer[1] : -1, PS->Blackjack.Returned);
	for (const FLOFeat& Feat : PS->Feats)
	{
		Out += FString::Printf(TEXT("|f%s=%lld"), *Feat.Id.ToString(), Feat.Value);
	}
	for (const int32 Tickets : PS->RankTickets)
	{
		Out += FString::Printf(TEXT("|t%d"), Tickets);
	}
	if (const ALOPlot* Plot = PS->ViewedPlot)
	{
		Out += FString::Printf(TEXT("|P%s%s%d%d%d%d%d%d%d|"), *Plot->PlotId.ToString(), *Plot->OwnerName, Plot->DoorLevel, Plot->StorageLevel, Plot->WorkshopLevel, Plot->GarageLevel, Plot->bShared, PS->bPlotManaged, PS->bPlotUsable) + FString::Join(PS->PlotJobs, TEXT(",")) + TEXT("|H") + FString::JoinBy(Plot->Plan, TEXT(","), [](const FName& N) { return N.ToString(); });
		for (const FLOItemInstance& Item : PS->PlotStorage.Items)
		{
			Out += FString::Printf(TEXT("|S%s%d"), *Item.InstanceId.ToString(), Item.Quantity);
		}
	}
	if (const ALOVehicle* Vehicle = Controller->TrunkVehicle.Get())
	{
		for (const FLOItemInstance& Item : Vehicle->Trunk.Items)
		{
			Out += TEXT("|T") + Item.InstanceId.ToString();
		}
	}
	if (const ALOInteractableActor* Source = Cast<ALOInteractableActor>(Controller->LootSource.Get()))
	{
		// The open loot container: rebuild when anyone takes from it or puts something back.
		if (const FLOInventoryData* Contents = Source->GetLootContents())
		{
			Out += FString::Printf(TEXT("|C%d,%d,%d"), Contents->Size.X, Contents->Size.Y, IsLootSearching(Source, *Contents));
			for (const FLOItemInstance& Item : Contents->Items)
			{
				Out += FString::Printf(TEXT("|C%s%d"), *Item.InstanceId.ToString(), Item.Quantity);
			}
		}
	}
	if (Controller->GetPage() == ELOMenuPage::Shop)
	{
		// The counter's shelves: rebuild when someone else buys the last one.
		if (const ALOShopCounter* Counter = GetShopCounter())
		{
			Out += TEXT("|Z") + Counter->ShopId.ToString();
			for (const FLOShopStockLeft& Line : Counter->StockLeft)
			{
				Out += FString::Printf(TEXT(",%d"), Line.Left);
			}
		}
	}
	Out += FString::Printf(TEXT("|V%d|D%d"), PS->Vehicles.Num(), PS->Deliveries);
	if (Controller->GetPage() == ELOMenuPage::Crew)
	{
		// Only what this page shows. Rebuilding for other reasons would wipe a half typed clan name.
		Out = FString::Join(PS->PartyMembers, TEXT(",")) + TEXT("|") + FString::Join(PS->ClanMembers, TEXT(",")) + TEXT("|") + FString::Join(PS->SocialInvites, TEXT(",")) + PS->ClanTag;
		for (TActorIterator<ALOPlayerState> It(Controller->GetWorld()); It; ++It)
		{
			Out += TEXT("|") + It->GetPlayerName() + It->ClanTag + (It->PartyId.IsValid() ? TEXT("p") : TEXT(""));
		}
		return Out;
	}
	for (const FLOItemInstance& Item : PS->Locker.Items)
	{
		Out += TEXT("|L") + Item.InstanceId.ToString();
	}
	return Out;
}

void SLOMenu::RefreshIfChanged()
{
	if (GetVisibility() != EVisibility::Collapsed && MakeSignature() != Signature)
	{
		Rebuild();
	}
}

/** The N map page: an invisible pad over the HUD's map. Wheel zooms, drag moves, right click sets a waypoint. */
class SLOMapPad : public SLeafWidget
{
public:
	SLATE_BEGIN_ARGS(SLOMapPad) {}
	SLATE_END_ARGS()

	void Construct(const FArguments&, TWeakObjectPtr<ALOPlayerController> InController) { Controller = InController; }
	virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D::ZeroVector; }
	virtual int32 OnPaint(const FPaintArgs&, const FGeometry&, const FSlateRect&, FSlateWindowElementList&, int32 LayerId, const FWidgetStyle&, bool) const override { return LayerId; }
	virtual FReply OnMouseWheel(const FGeometry& Geometry, const FPointerEvent& Event) override
	{
		if (ALOHUD* Hud = GetHud())
		{
			Hud->MapZoom(Event.GetWheelDelta(), ToPixels(Geometry, Event));
		}
		return FReply::Handled();
	}
	virtual FReply OnMouseButtonDown(const FGeometry& Geometry, const FPointerEvent& Event) override
	{
		if (Event.GetEffectingButton() == EKeys::RightMouseButton)
		{
			if (ALOHUD* Hud = GetHud())
			{
				Hud->MapPoint(ToPixels(Geometry, Event));
			}
			return FReply::Handled();
		}
		if (Event.GetEffectingButton() == EKeys::LeftMouseButton)
		{
			bDragging = true;
			return FReply::Handled().CaptureMouse(SharedThis(this));
		}
		return FReply::Unhandled();
	}
	virtual FReply OnMouseButtonUp(const FGeometry&, const FPointerEvent& Event) override
	{
		if (Event.GetEffectingButton() == EKeys::LeftMouseButton && bDragging)
		{
			bDragging = false;
			return FReply::Handled().ReleaseMouseCapture();
		}
		return FReply::Unhandled();
	}
	virtual FReply OnMouseMove(const FGeometry&, const FPointerEvent& Event) override
	{
		if (bDragging)
		{
			if (ALOHUD* Hud = GetHud())
			{
				Hud->MapPan(Event.GetCursorDelta());
			}
			return FReply::Handled();
		}
		return FReply::Unhandled();
	}
	virtual void OnMouseCaptureLost(const FCaptureLostEvent&) override { bDragging = false; }

private:
	ALOHUD* GetHud() const { return Controller.IsValid() ? Cast<ALOHUD>(Controller->GetHUD()) : nullptr; }
	/** The pad fills the viewport, so its own pixels are the canvas pixels. */
	static FVector2D ToPixels(const FGeometry& Geometry, const FPointerEvent& Event) { return Event.GetScreenSpacePosition() - Geometry.GetAbsolutePosition(); }
	TWeakObjectPtr<ALOPlayerController> Controller;
	bool bDragging = false;
};

void SLOMenu::Rebuild()
{
	const ELOMenuPage Page = Controller.IsValid() ? Controller->GetPage() : ELOMenuPage::None;
	Signature = MakeSignature();
	if (Page == ELOMenuPage::None || !Controller->GetPlayerState<ALOPlayerState>())
	{
		bCapturingKey = false;
		SetVisibility(EVisibility::Collapsed);
		ChildSlot[SNullWidget::NullWidget];
		return;
	}
	SetVisibility(EVisibility::Visible);
	if (Page == ELOMenuPage::Map)
	{
		// The HUD draws the map; this page only holds the keys and the mouse.
		ChildSlot.HAlign(HAlign_Fill).VAlign(VAlign_Fill)[SNew(SLOMapPad, Controller)];
		return;
	}
	TSharedRef<SVerticalBox> Root = SNew(SVerticalBox);
	switch (Page)
	{
	case ELOMenuPage::Inventory: BuildInventory(Root); break;
	case ELOMenuPage::Unlocks: BuildUnlocks(Root); break;
	case ELOMenuPage::Outfitter: BuildOutfitter(Root); break;
	case ELOMenuPage::Market: BuildMarket(Root); break;
	case ELOMenuPage::Settings: BuildSettings(Root); break;
	case ELOMenuPage::Rook: BuildRook(Root); break;
	case ELOMenuPage::Locker: BuildLocker(Root); break;
	case ELOMenuPage::Travel: BuildTravel(Root); break;
	case ELOMenuPage::ShiftOver: BuildShiftOver(Root); break;
	case ELOMenuPage::Duty: BuildDuty(Root); break;
	case ELOMenuPage::Fence: BuildFence(Root); break;
	case ELOMenuPage::Crew: BuildCrew(Root); break;
	case ELOMenuPage::Plot: BuildPlot(Root); break;
	case ELOMenuPage::Storage: BuildStorage(Root); break;
	case ELOMenuPage::Workshop: BuildWorkshop(Root); break;
	case ELOMenuPage::Vehicles: BuildVehicles(Root); break;
	case ELOMenuPage::Trunk: BuildTrunk(Root); break;
	case ELOMenuPage::Loot: BuildLoot(Root); break;
	case ELOMenuPage::Shop: BuildShop(Root); break;
	case ELOMenuPage::Codex: BuildCodex(Root); break;
	case ELOMenuPage::Money: BuildMoney(Root); break;
	case ELOMenuPage::Barter: BuildBarter(Root); break;
	case ELOMenuPage::Wardrobe: BuildWardrobe(Root); break;
	case ELOMenuPage::Board: BuildBoard(Root); break;
	case ELOMenuPage::Blackjack: BuildBlackjack(Root); break;
	case ELOMenuPage::Smuggler: BuildSmuggler(Root); break;
	case ELOMenuPage::Stash: BuildStash(Root); break;
	case ELOMenuPage::HousePlan: BuildHousePlan(Root); break;
	default: BuildExtracted(Root); break;
	}
	// The world dims behind the page; the page is a grimy olive-black board with a yellow lip and a stripe of hazard tape.
	ChildSlot.HAlign(HAlign_Fill).VAlign(VAlign_Fill)
	[
		SNew(SOverlay)
		+ SOverlay::Slot()[SNew(SImage).Image(FCoreStyle::Get().GetBrush("WhiteBrush")).ColorAndOpacity(FLinearColor(0.f, 0.f, 0.f, 0.45f)).Visibility(EVisibility::HitTestInvisible)]
		+ SOverlay::Slot()[SNew(SImage).Image(LOStyle::Brush("Vignette")).Visibility(EVisibility::HitTestInvisible)]
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight()[SNew(SBox).HeightOverride(4.f)[SNew(SImage).Image(FCoreStyle::Get().GetBrush("WhiteBrush")).ColorAndOpacity(LOStyle::Accent)]]
			+ SVerticalBox::Slot().AutoHeight()
			[
				SNew(SOverlay)
				+ SOverlay::Slot()[SNew(SImage).Image(FCoreStyle::Get().GetBrush("WhiteBrush")).ColorAndOpacity(FLinearColor(0.01f, 0.012f, 0.008f, 0.95f))]
				+ SOverlay::Slot()[SNew(SImage).Image(LOStyle::Brush("Camo")).ColorAndOpacity(FLinearColor(0.35f, 0.4f, 0.2f, 0.05f))]
				+ SOverlay::Slot()[SNew(SImage).Image(LOStyle::Brush("Grime")).ColorAndOpacity(FLinearColor(1.f, 1.f, 1.f, 0.03f))]
				+ SOverlay::Slot().Padding(30.f, 26.f)[Root]
			]
			+ SVerticalBox::Slot().AutoHeight()[LOStyle::Hazard(5.f)]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Right).Padding(0, 6, 0, 0)
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth().Padding(0, 0, 6, 0)[SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor(LOStyle::Text).Padding(FMargin(6, 1))[SNew(STextBlock).Text(LOCTEXT("EscKey", "ESC")).Font(LOStyle::Heading(11)).ColorAndOpacity(LOStyle::AccentText)]]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[SNew(STextBlock).Text(LOCTEXT("EscClose", "CLOSE")).Font(LOStyle::Heading(12)).ColorAndOpacity(LOStyle::Dim)]
			]
		]
	];
}

void SLOMenu::ClickCell(FIntPoint Cell)
{
	if (Selected.IsValid() && Controller.IsValid())
	{
		Controller->ServerMoveItem(Selected, Cell, bSelectedRotated);
		Selected.Invalidate();
	}
}

TSharedRef<SWidget> SLOMenu::MakeGrid(const FLOInventoryData& Inventory, TFunction<void(const FGuid&)> OnItem)
{
	const bool bTransfer = bool(OnItem);
	const float Unit = CellSize;
	TSharedRef<SConstraintCanvas> Canvas = SNew(SConstraintCanvas);
	auto Place = [&Canvas, Unit](FIntPoint Pos, FIntPoint Size, TSharedRef<SWidget> Widget)
	{
		Canvas->AddSlot().Anchors(FAnchors(0.f)).Alignment(FVector2D::ZeroVector)
			.Offset(FMargin(Pos.X * Unit + 1.f, Pos.Y * Unit + 1.f, Size.X * Unit - 2.f, Size.Y * Unit - 2.f))[Widget];
	};
	for (int32 Y = 0; Y < Inventory.Size.Y; ++Y)
	{
		for (int32 X = 0; X < Inventory.Size.X; ++X)
		{
			const FIntPoint Cell(X, Y);
			Place(Cell, FIntPoint(1, 1), SNew(SButton).IsFocusable(false).ButtonStyle(&GetMenuButtonStyle()).ButtonColorAndOpacity(FLinearColor(0.03f, 0.034f, 0.024f))
				.OnClicked_Lambda([this, Cell, bTransfer]() { if (!bTransfer) { ClickCell(Cell); } return FReply::Handled(); }));
		}
	}
	for (const FLOItemInstance& Item : Inventory.Items)
	{
		if (Item.bEquipped)
		{
			continue;
		}
		const FLOItemRow* Row = ULOGameSettings::FindItem(Item.ItemId);
		const FText Name = Row ? Row->DisplayName : FText::FromName(Item.ItemId);
		const FText Label = Item.bContested ? FText::Format(LOCTEXT("ContestedItem", "{0} x{1}\nCONTESTED"), Name, Item.Quantity) : FText::Format(LOCTEXT("Item", "{0} x{1}"), Name, Item.Quantity);
		const bool bPicked = Item.InstanceId == Selected;
		const FLinearColor Color = Item.bContested ? FLinearColor(0.75f, 0.22f, 0.03f) : LOStyle::Rarity(Row ? Row->Tier : 0);
		const FGuid Id = Item.InstanceId;
		const bool bRotated = Item.bRotated;
		const FIntPoint Foot = FLOInventoryData::GetFootprint(Item);
		const float IconSize = FMath::Min(Foot.X, Foot.Y) * Unit * 0.62f;
		const FSlateBrush* Picture = LOStyle::ItemPicture(Item.ItemId);
		Place(Item.Pos, Foot, SNew(SButton).IsFocusable(false).ButtonStyle(&GetMenuButtonStyle()).ButtonColorAndOpacity(FLinearColor::White).ContentPadding(0.f)
			.OnClicked_Lambda([this, Id, bRotated, OnItem]()
			{
				if (OnItem)
				{
					OnItem(Id);
				}
				else
				{
					Selected = Id;
					bSelectedRotated = bRotated;
					Rebuild();
				}
				return FReply::Handled();
			})
			[
				SNew(SOverlay)
				+ SOverlay::Slot()[SNew(SImage).Image(LOStyle::Brush("Tile")).ColorAndOpacity(Color)]
				+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)
				[
					// The rendered picture fills the item's footprint (turned with it); the flat icon sits small in the middle.
					SNew(SBox).WidthOverride(Picture ? (bRotated ? Foot.Y : Foot.X) * Unit * 0.92f : IconSize).HeightOverride(Picture ? (bRotated ? Foot.X : Foot.Y) * Unit * 0.78f : IconSize)
					.RenderTransform(FSlateRenderTransform(FQuat2D(bRotated ? FMath::DegreesToRadians(90.f) : 0.f))).RenderTransformPivot(FVector2D(0.5f))
					[SNew(SScaleBox).Stretch(EStretch::ScaleToFit)[SNew(SImage).Image(Picture ? Picture : LOStyle::Icon(LOStyle::ItemIcon(Item.ItemId))).ColorAndOpacity(FLinearColor(1.f, 1.f, 1.f, Picture ? 1.f : 0.85f))]]
				]
				+ SOverlay::Slot().VAlign(VAlign_Bottom).Padding(4.f, 0.f, 4.f, 2.f)[SNew(STextBlock).Text(Name).AutoWrapText(true).Font(LOStyle::Body(7)).ColorAndOpacity(LOStyle::Text).ShadowOffset(FVector2D(1, 1))]
				+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Top).Padding(3.f)[SNew(STextBlock).Visibility(Item.Quantity > 1 ? EVisibility::Visible : EVisibility::Collapsed).Text(FText::AsNumber(Item.Quantity)).Font(LOStyle::Heading(11)).ColorAndOpacity(LOStyle::Text).ShadowOffset(FVector2D(1, 1))]
				+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(3.f)[SNew(STextBlock).Visibility(Item.bContested ? EVisibility::Visible : EVisibility::Collapsed).Text(LOCTEXT("HotTag", "HOT")).Font(LOStyle::Heading(10)).ColorAndOpacity(FLinearColor(1.f, 0.85f, 0.3f))]
				+ SOverlay::Slot()[SNew(SImage).Visibility(bPicked ? EVisibility::HitTestInvisible : EVisibility::Collapsed).Image(LOStyle::Brush("Brackets")).ColorAndOpacity(LOStyle::Accent)]
			]);
	}
	return SNew(SBox).WidthOverride(Inventory.Size.X * Unit).HeightOverride(Inventory.Size.Y * Unit)[Canvas];
}

void SLOMenu::BuildMarket(TSharedRef<SVerticalBox> Root)
{
	const ALOPlayerState* PS = Controller->GetPlayerState<ALOPlayerState>();
	TArray<FGuid> Sellable;
	int64 Total = 0;
	Root->AddSlot().AutoHeight().Padding(0, 0, 0, 12)[MakeMenuText(LOCTEXT("MarketTitle", "TRADE"), 20)];
	for (const FLOItemInstance& Item : PS->Inventory.Items)
	{
		const int32 Value = ULOGameSettings::GetItemValue(Item);
		if (!Item.ExtractionId.IsValid() || Item.bContested || Item.bEquipped || Value <= 0)
		{
			continue;
		}
		Sellable.Add(Item.InstanceId);
		Total += Value;
		const FLOItemRow* Row = ULOGameSettings::FindItem(Item.ItemId);
		Root->AddSlot().AutoHeight().Padding(0, 2)[MakeMenuText(FText::Format(LOCTEXT("MarketRow", "{0} x{1}   {2}"), Row ? Row->DisplayName : FText::GetEmpty(), Item.Quantity, Value), 12)];
	}
	if (Sellable.IsEmpty())
	{
		Root->AddSlot().AutoHeight()[MakeMenuText(LOCTEXT("NothingToSell", "No secured goods to sell."), 12, FLinearColor(0.7f, 0.7f, 0.7f))];
	}
	TSharedRef<SHorizontalBox> Buttons = SNew(SHorizontalBox);
	Root->AddSlot().AutoHeight().Padding(0, 14, 0, 0)[Buttons];
	if (!Sellable.IsEmpty())
	{
		Buttons->AddSlot().AutoWidth().Padding(0, 0, 8, 0)[MakeButton(FText::Format(LOCTEXT("SellAll", "Sell all for {0}"), FMath::FloorToInt64(Total * ULOGameSettings::Get().MarketRate)), [this, Sellable]()
		{
			if (!PendingSale.IsValid())
			{
				PendingSale = FGuid::NewGuid();
				PendingItems = Sellable;
			}
			Controller->ServerSell(PendingSale, PendingItems);
		})];
	}
	Buttons->AddSlot().AutoWidth()[MakeButton(LOCTEXT("Leave", "Leave"), [this]() { Controller->SetPage(ELOMenuPage::None); })];
}

void SLOMenu::BuildFence(TSharedRef<SVerticalBox> Root)
{
	const ALOPlayerState* PS = Controller->GetPlayerState<ALOPlayerState>();
	const ULOGameSettings& Settings = ULOGameSettings::Get();
	int64 Total = 0;
	for (const FLOItemInstance& Item : PS->Inventory.Items)
	{
		Total += Item.bContested && !Item.bEquipped ? ULOGameSettings::GetItemValue(Item) : 0;
	}
	const float Rate = Settings.FenceRate + Settings.FenceHeatBonus * FMath::FloorToFloat(PS->Heat);
	Root->AddSlot().AutoHeight()[MakeMenuText(LOCTEXT("FenceTitle", "THE FENCE"), 20, FLinearColor(1.f, 0.5f, 0.2f))];
	Root->AddSlot().AutoHeight().Padding(0, 6, 0, 12)[MakeMenuText(FText::Format(LOCTEXT("FenceHelp", "Hot goods, cash now, no questions. Paying {0}% today. The more they want you, the better I pay."), FText::AsNumber(FMath::RoundToInt(Rate * 100.f))), 12)];
	if (Total > 0)
	{
		Root->AddSlot().AutoHeight().Padding(0, 4)[MakeButton(FText::Format(LOCTEXT("FenceAll", "Sell everything hot for {0}"), FMath::FloorToInt64(Total * Rate)), [this]()
		{
			if (!PendingSale.IsValid())
			{
				PendingSale = FGuid::NewGuid();
			}
			Controller->ServerFence(PendingSale);
		})];
	}
	else
	{
		Root->AddSlot().AutoHeight()[MakeMenuText(LOCTEXT("FenceNone", "You have nothing I want."), 12, FLinearColor(0.7f, 0.7f, 0.7f))];
	}
	Root->AddSlot().AutoHeight().Padding(0, 8, 0, 0)[MakeButton(LOCTEXT("Leave", "Leave"), [this]() { Controller->SetPage(ELOMenuPage::None); })];
}

void SLOMenu::BuildSmuggler(TSharedRef<SVerticalBox> Root)
{
	const ALOPlayerState* PS = Controller->GetPlayerState<ALOPlayerState>();
	const UWorld* World = Controller->GetWorld();
	const float Bonus = ALOSmugglerVan::Bonus(World, PS);
	int64 Cost = 0;
	int32 Cases = 0;
	Root->AddSlot().AutoHeight()[LOStyle::PageTitle(LOCTEXT("VanTitle", "SMUGGLER'S VAN"), LOCTEXT("VanKicker", "CARGO, NO PAPERS"))];
	Root->AddSlot().AutoHeight().Padding(0, 6, 0, 10)[MakeMenuText(LOCTEXT("VanHelp", "Sealed cargo cases only, hot or clean. Hold ground out here and I pay more. Cash on the floor, so count it fast."), 12)];
	for (const FLOItemInstance& Item : PS->Inventory.Items)
	{
		if (!LOSettlement::IsCargo(Item.ItemId) || Item.bEquipped || Item.bFactionIssue)
		{
			continue;
		}
		const int32 Value = ULOGameSettings::GetItemValue(Item);
		const FLOItemRow* Row = ULOGameSettings::FindItem(Item.ItemId);
		Cost += Value;
		++Cases;
		Root->AddSlot().AutoHeight().Padding(0, 2)[MakeMenuText(FText::Format(LOCTEXT("VanRow", "{0}{1}   ${2}"), Row ? Row->DisplayName : FText::FromName(Item.ItemId), Item.bContested ? LOCTEXT("VanHot", "  (hot)") : FText::GetEmpty(), FText::AsNumber(Value)), 12)];
	}
	const int64 Base = FMath::FloorToInt64(Cost * ULOGameSettings::Get().SmugglerRate);
	const int64 Total = FMath::FloorToInt64(Cost * (ULOGameSettings::Get().SmugglerRate + Bonus));
	Root->AddSlot().AutoHeight().Padding(0, 10, 0, 0)[MakeMenuText(FText::Format(LOCTEXT("VanCost", "Cargo cost   ${0}"), FText::AsNumber(Base)), 13)];
	Root->AddSlot().AutoHeight().Padding(0, 2)[MakeMenuText(FText::Format(LOCTEXT("VanBonus", "Sale bonus +{0}% (territory held)   ${1}"), FText::AsNumber(FMath::RoundToInt(Bonus * 100.f)), FText::AsNumber(Total - Base)), 13, Bonus > 0.f ? LOStyle::Accent : LOStyle::Dim)];
	Root->AddSlot().AutoHeight().Padding(0, 6, 0, 12)[MakeMenuText(FText::Format(LOCTEXT("VanTotal", "TOTAL PROFIT   ${0}"), FText::AsNumber(Total)), 20, FLinearColor(1.f, 0.85f, 0.2f))];
	if (Cases > 0)
	{
		Root->AddSlot().AutoHeight().Padding(0, 4)[MakeButton(LOCTEXT("VanDeal", "Make the deal"), [this]()
		{
			if (!PendingSale.IsValid())
			{
				PendingSale = FGuid::NewGuid();
			}
			Controller->ServerSmuggle(PendingSale);
		})];
	}
	else
	{
		Root->AddSlot().AutoHeight()[MakeMenuText(LOCTEXT("VanNone", "No cargo cases on you."), 12, FLinearColor(0.7f, 0.7f, 0.7f))];
	}
	Root->AddSlot().AutoHeight().Padding(0, 8, 0, 0)[MakeButton(LOCTEXT("Leave", "Leave"), [this]() { Controller->SetPage(ELOMenuPage::None); })];
}

void SLOMenu::OnSaleResult(const FGuid& SaleId)
{
	if (SaleId == PendingSale)
	{
		PendingSale.Invalidate();
		PendingItems.Reset();
	}
}

void SLOMenu::BuildSettings(TSharedRef<SVerticalBox> Root)
{
	BuildTabs(Root);
	Root->AddSlot().AutoHeight().Padding(0, 0, 0, 8)[MakeMenuText(LOCTEXT("SettingsTitle", "SETTINGS"), 20)];

	// Graphics, display, camera and controls pages: every change applies at once and is saved.
	LOSettingsPanel::Build(Root, SettingsTab, [this]() { Rebuild(); }, [this](TSharedRef<SVerticalBox> Page)
	{
		ULOUserSettings& Settings = ULOUserSettings::Get();
		const bool bHold = Settings.InteractMode == ELOInteractMode::Hold;
		Page->AddSlot().AutoHeight().Padding(0, 4)[MakeButton(bHold ? LOCTEXT("ModeHold", "Interaction: Hold") : LOCTEXT("ModePress", "Interaction: Press"), [this, bHold]()
		{
			ULOUserSettings::Get().InteractMode = bHold ? ELOInteractMode::Press : ELOInteractMode::Hold;
			ULOUserSettings::Get().SaveSettings();
			Rebuild();
		})];
		Page->AddSlot().AutoHeight().Padding(0, 4)[MakeButton(bCapturingKey ? LOCTEXT("PressKey", "Press a key...") : FText::Format(LOCTEXT("BindKey", "Interact key: {0}"), Settings.InteractKey.GetDisplayName()), [this]()
		{
			bCapturingKey = true;
			Rebuild();
		})];
		Page->AddSlot().AutoHeight().Padding(0, 4)[MakeMenuText(LOCTEXT("SettingsNote", "Changes apply to your next interaction."), 10, FLinearColor(0.7f, 0.7f, 0.7f))];
		Page->AddSlot().AutoHeight().Padding(0, 14)[MakeMenuText(LOCTEXT("Keys", "WASD move or drive     Shift run     Space jump     Left Ctrl crouch\nLeft mouse fire     Right mouse (hold) aim     Middle mouse sights     R reload     1 primary     2 sidearm\nM mask     G hands up     H med kit     T trunk\nTab gear     U logistics     P party     K codex     N map     O settings"), 12)];
	});
	Root->AddSlot().AutoHeight().Padding(0, 10, 0, 0)[MakeButton(LOCTEXT("Close", "Close"), [this]() { Controller->SetPage(ELOMenuPage::None); })];
}

FReply SLOMenu::OnKeyDown(const FGeometry& Geometry, const FKeyEvent& Event)
{
	if (!Controller.IsValid())
	{
		return FReply::Unhandled();
	}
	const FKey Key = Event.GetKey();
	if (bCapturingKey)
	{
		bCapturingKey = false;
		if (!ALOPlayerController::IsReservedKey(Key))
		{
			ULOUserSettings::Get().InteractKey = Key;
			ULOUserSettings::Get().SaveSettings();
			Controller->ApplyInteractKey();
		}
		Rebuild();
		return FReply::Handled();
	}
	if (Controller->GetPage() == ELOMenuPage::Map && (Key == EKeys::SpaceBar || Key == EKeys::Add || Key == EKeys::Subtract || Key == EKeys::Equals || Key == EKeys::Hyphen))
	{
		if (ALOHUD* Hud = Cast<ALOHUD>(Controller->GetHUD()))
		{
			if (Key == EKeys::SpaceBar)
			{
				Hud->MapReset(!bMapOnMe);
				bMapOnMe = !bMapOnMe;
			}
			else
			{
				Hud->MapZoom(Key == EKeys::Add || Key == EKeys::Equals ? 1.f : -1.f, FVector2D(-1.f, -1.f));
			}
		}
		return FReply::Handled();
	}
	if (Key == EKeys::Escape || Key == EKeys::Tab || (Key == EKeys::K && Controller->GetPage() == ELOMenuPage::Codex) || (Key == EKeys::N && Controller->GetPage() == ELOMenuPage::Map))
	{
		Controller->SetPage(ELOMenuPage::None);
		return FReply::Handled();
	}
	return FReply::Unhandled();
}

void SLOMenu::BuildRook(TSharedRef<SVerticalBox> Root)
{
	const ALOPlayerState* PS = Controller->GetPlayerState<ALOPlayerState>();
	Root->AddSlot().AutoHeight()[MakeMenuText(LOCTEXT("RookTitle", "ROOK"), 20)];
	Root->AddSlot().AutoHeight().Padding(0, 6, 0, 14)[MakeMenuText(PS->bStarterKitClaimed
		? LOCTEXT("RookBack", "Still in one piece. Your locker is where you left it, and the board is lit.")
		: LOCTEXT("RookHello", "First time at the Perch? Grab a kit. Ashford Reach can wait."), 14)];
	if (!PS->bStarterKitClaimed)
	{
		Root->AddSlot().AutoHeight().Padding(0, 4)[MakeButton(LOCTEXT("RookKit", "Grab a kit"), [this]() { Controller->ServerClaimKit(); })];
	}
	Root->AddSlot().AutoHeight().Padding(0, 4)[MakeButton(LOCTEXT("RookLocker", "Where is my locker?"), [this]()
	{
		Controller->GuideTo(ALOLocker::StaticClass(), LOCTEXT("GuideLocker", "LOCKER"));
		Controller->SetPage(ELOMenuPage::None);
	})];
	Root->AddSlot().AutoHeight().Padding(0, 4)[MakeButton(LOCTEXT("RookTravel", "Where can I go from here?"), [this]()
	{
		Controller->GuideTo(ALOTravelTerminal::StaticClass(), LOCTEXT("GuideTravel", "TRAVEL BOARD"));
		Controller->SetPage(ELOMenuPage::None);
	})];
	Root->AddSlot().AutoHeight().Padding(0, 4)[MakeButton(LOCTEXT("RookBoard", "Show me the board"), [this]() { Controller->SetPage(ELOMenuPage::Unlocks); })];
	Root->AddSlot().AutoHeight().Padding(0, 4)[MakeButton(FText::Format(LOCTEXT("RookStash", "Cash Stash ({0})"), FText::Format(LOCTEXT("RookStashSum", "${0}"), FText::AsNumber(PS->Stash))), [this]() { Controller->SetPage(ELOMenuPage::Stash); })];
	Root->AddSlot().AutoHeight().Padding(0, 4)[MakeButton(LOCTEXT("Leave", "Leave"), [this]() { Controller->SetPage(ELOMenuPage::None); })];
}

void SLOMenu::BuildLocker(TSharedRef<SVerticalBox> Root)
{
	const ALOPlayerState* PS = Controller->GetPlayerState<ALOPlayerState>();
	Root->AddSlot().AutoHeight()[MakeMenuText(LOCTEXT("LockerTitle", "YOUR LOCKER"), 20)];
	if (PS->Deliveries > 0)
	{
		Root->AddSlot().AutoHeight().Padding(0, 6)[MakeButton(FText::Format(LOCTEXT("Deliveries", "Collect deliveries from your last haul ({0})"), PS->Deliveries), [this]() { Controller->ServerCollectDeliveries(); })];
	}
	Root->AddSlot().AutoHeight().Padding(0, 4, 0, 12)[MakeMenuText(LOCTEXT("LockerHelp", "Click an item to move it across. Only you can open this."), 10, FLinearColor(0.7f, 0.7f, 0.7f))];
	Root->AddSlot().AutoHeight()
	[
		SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth().Padding(0, 0, 24, 0)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight()[MakeMenuText(LOCTEXT("LockerCarried", "CARRIED"), 12)]
			+ SVerticalBox::Slot().AutoHeight()[MakeGrid(PS->Inventory, [this](const FGuid& Id) { Controller->ServerLockerMove(Id, true); })]
		]
		+ SHorizontalBox::Slot().AutoWidth()
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight()[MakeMenuText(LOCTEXT("LockerStored", "STORED"), 12)]
			+ SVerticalBox::Slot().AutoHeight()[MakeGrid(PS->Locker, [this](const FGuid& Id) { Controller->ServerLockerMove(Id, false); })]
		]
	];
	Root->AddSlot().AutoHeight().Padding(0, 14, 0, 0)[MakeButton(LOCTEXT("Close", "Close"), [this]() { Controller->SetPage(ELOMenuPage::None); })];
}

void SLOMenu::BuildDuty(TSharedRef<SVerticalBox> Root)
{
	const ALOPlayerState* PS = Controller->GetPlayerState<ALOPlayerState>();
	Root->AddSlot().AutoHeight()[MakeMenuText(LOCTEXT("DutyTitle", "DUTY OFFICER  //  REGISTRATION"), 20, FLinearColor(0.3f, 0.6f, 1.f))];
	{
		static const FText Lines[] = {
			LOCTEXT("Officer0", "\"Sign here, pick a rank, draw your kit. Bring it all back at the end of the shift.\""),
			LOCTEXT("Officer1", "\"Masks mean trouble. A raid alert goes to every officer on shift.\""),
			LOCTEXT("Officer2", "\"Hands up means hands up. Arrest them, don't drop them: the pool pays more.\""),
			LOCTEXT("Officer3", "\"Evidence comes back to this window. Your salary waits here when you're done.\""),
			LOCTEXT("Officer4", "\"Die on shift and you're back here on the same ticket. Don't make a habit of it.\""),
		};
		const int32 Count = UE_ARRAY_COUNT(Lines);
		Root->AddSlot().AutoHeight().Padding(0, 6, 0, 0)[MakeMenuText(OfficerLine < 0 ? LOCTEXT("OfficerHello", "\"Next. Name and rank.\"") : Lines[OfficerLine % Count], 12, FLinearColor(0.85f, 0.85f, 0.75f))];
		Root->AddSlot().AutoHeight().Padding(0, 4, 0, 0).HAlign(HAlign_Left)[MakeButton(LOCTEXT("Speak", "Speak"), [this, Count]() { OfficerLine = (OfficerLine + 1) % Count; Rebuild(); })];
	}
	Root->AddSlot().AutoHeight().Padding(0, 4, 0, 12)[MakeMenuText(FText::Format(LOCTEXT("DutyHelp", "A ticket is used each time you deploy, including after a death. Out of tickets, you carry on as a Rookie. Scrip: {0}"), FText::AsNumber(PS->Currency)), 10, FLinearColor(0.7f, 0.7f, 0.7f))];
	const TArray<FLOBlueforRank>& Ranks = ULOGameSettings::Get().BlueforRanks;
	for (int32 Index = 0; Index < Ranks.Num(); ++Index)
	{
		const uint8 Rank = uint8(Index);
		const int32 Tickets = PS->RankTickets.IsValidIndex(Index) ? PS->RankTickets[Index] : 0;
		TSharedRef<SHorizontalBox> Line = SNew(SHorizontalBox);
		Root->AddSlot().AutoHeight().Padding(0, 4)[Line];
		Line->AddSlot().AutoWidth().Padding(0, 0, 8, 0)[MakeButton(Index == 0 ? FText::Format(LOCTEXT("DutyFree", "{0}: free"), Ranks[Index].DisplayName)
			: FText::Format(LOCTEXT("DutyRank", "{0}: {1} tickets"), Ranks[Index].DisplayName, FText::AsNumber(Tickets)), [this, Rank]() { Controller->ServerGoOnDuty(Rank); })];
		if (Index > 0)
		{
			Line->AddSlot().AutoWidth().Padding(0, 0, 8, 0)[MakeButton(FText::Format(LOCTEXT("DutyBuy", "Buy ticket: {0}"), FText::AsNumber(Ranks[Index].TicketPrice)), [this, Rank]() { Controller->ServerBuyTicket(Rank); })];
		}
		Line->AddSlot().AutoWidth().VAlign(VAlign_Center)[MakeMenuText(FText::Format(LOCTEXT("DutyStats", "health {0}, damage {1}"), FText::AsNumber(int32(Ranks[Index].MaxHealth)), FText::AsNumber(int32(Ranks[Index].WeaponDamage))), 10, FLinearColor(0.7f, 0.7f, 0.7f))];
	}
	Root->AddSlot().AutoHeight().Padding(0, 10, 0, 0)[MakeButton(LOCTEXT("Leave", "Leave"), [this]() { Controller->SetPage(ELOMenuPage::None); })];
}

void SLOMenu::BuildExtracted(TSharedRef<SVerticalBox> Root)
{
	Root->AddSlot().AutoHeight()[MakeMenuText(LOCTEXT("OutTitle", "YOU MADE IT OUT"), 24, FLinearColor(0.5f, 1.f, 0.6f))];
	Root->AddSlot().AutoHeight().Padding(0, 8, 0, 14)[MakeMenuText(FText::Format(LOCTEXT("OutBody", "{0} items secured. Return to a fresh Ashford Reach, then mask up at the market to sell them."), Controller->LastSecured), 13)];
	Root->AddSlot().AutoHeight()[MakeGrid(Controller->GetPlayerState<ALOPlayerState>()->Inventory)];
	Root->AddSlot().AutoHeight().Padding(0, 14, 0, 0)[MakeButton(LOCTEXT("Return", "Return as Settler"), [this]() { Controller->ServerReturnAsSettler(); })];
	// What happens after Return: the HUD notices are hidden behind this page while a fresh copy opens.
	Root->AddSlot().AutoHeight().Padding(0, 8, 0, 0)
	[
		SNew(STextBlock).Font(LOStyle::Body(12)).ColorAndOpacity(FLinearColor(0.7f, 0.7f, 0.7f)).AutoWrapText(true)
		.Text_Lambda([this]() { return Controller.IsValid() ? Controller->ReturnStatus : FText::GetEmpty(); })
		.Visibility_Lambda([this]() { return Controller.IsValid() && !Controller->ReturnStatus.IsEmpty() ? EVisibility::Visible : EVisibility::Collapsed; })
	];
}

#undef LOCTEXT_NAMESPACE
