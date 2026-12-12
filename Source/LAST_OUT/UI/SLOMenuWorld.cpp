// LAST OUT - property, storage, workshop, vehicle, trunk and world map pages.
#include "EngineUtils.h"
#include "Player/LOCharacter.h"
#include "Player/LOPlayerController.h"
#include "Player/LOPlayerState.h"
#include "Styling/CoreStyle.h"
#include "UI/SLOMenu.h"
#include "UI/LOStyle.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SConstraintCanvas.h"
#include "Widgets/SBoxPanel.h"
#include "World/LOBase.h"
#include "World/LOInfra.h"
#include "World/LOVehicle.h"
#include "World/LOWorldActors.h"

#define LOCTEXT_NAMESPACE "LastOut"

static const FLinearColor WorldDimText(0.7f, 0.7f, 0.7f);

void SLOMenu::BuildPlot(TSharedRef<SVerticalBox> Root)
{
	const ALOPlayerState* PS = Controller->GetPlayerState<ALOPlayerState>();
	const ALOPlot* Plot = PS->ViewedPlot;
	if (!Plot)
	{
		return;
	}
	auto Act = [this](ELOPlotAction Action, FName Arg = NAME_None, const FString& Target = FString())
	{
		Controller->ServerPlot(uint8(Action), Arg, FGuid(), Target);
	};
	Root->AddSlot().AutoHeight()[MakeMenuText(FText::Format(LOCTEXT("PlotTitle", "{0}   TIER {1}"), FText::FromName(Plot->PlotId), Plot->Tier), 20)];
	Root->AddSlot().AutoHeight().Padding(0, 4, 0, 6)[MakeMenuText(Plot->Tier <= 1 ? LOCTEXT("PlotQuiet", "Quiet ground. Nobody can fight or raid here.") : LOCTEXT("PlotLoud", "Contested ground. Bases here can be raided with a decoder."), 11, WorldDimText)];
	// Infrastructure nearby: what living here gets you.
	bool bAnyInfra = false;
	for (const ELOInfraKind Kind : { ELOInfraKind::Armoury, ELOInfraKind::Quartermaster, ELOInfraKind::FieldLab })
	{
		if (LOInfra::Has(Plot->InfraMask, Kind))
		{
			bAnyInfra = true;
			Root->AddSlot().AutoHeight().Padding(0, 1)[MakeMenuText(FText::Format(LOCTEXT("PlotInfra", "+ {0}: {1}"), LOInfra::Name(Kind), LOInfra::Describe(Kind)), 11, FLinearColor(0.55f, 1.f, 0.5f))];
		}
	}
	if (!bAnyInfra)
	{
		Root->AddSlot().AutoHeight().Padding(0, 1)[MakeMenuText(LOCTEXT("PlotNoInfra", "No infrastructure nearby."), 11, WorldDimText)];
	}
	Root->AddSlot().AutoHeight().Padding(0, 0, 0, 8)[SNullWidget::NullWidget];
	if (Plot->OwnerName.IsEmpty())
	{
		Root->AddSlot().AutoHeight()[MakeButton(FText::Format(LOCTEXT("PlotBuy", "Buy for {0} scrip"), FText::AsNumber(Plot->GetPrice())), [Act]() { Act(ELOPlotAction::Buy); })];
	}
	else
	{
		Root->AddSlot().AutoHeight().Padding(0, 0, 0, 8)[MakeMenuText(FText::Format(LOCTEXT("PlotOwner", "Owner: {0}. {1}"), FText::FromString(Plot->OwnerName), Plot->bShared ? LOCTEXT("SharedYes", "Shared with party and clan") : LOCTEXT("SharedNo", "Private")), 13)];
		if (PS->bPlotManaged)
		{
			struct FUpgrade { const TCHAR* Id; FText Name; int32 Level; };
			for (const FUpgrade& Up : { FUpgrade{ TEXT("Door"), LOCTEXT("UpDoor", "Door"), Plot->DoorLevel }, FUpgrade{ TEXT("Storage"), LOCTEXT("UpStorage", "Storage"), Plot->StorageLevel },
				FUpgrade{ TEXT("Workshop"), LOCTEXT("UpWorkshop", "Workshop"), Plot->WorkshopLevel }, FUpgrade{ TEXT("Garage"), LOCTEXT("UpGarage", "Garage"), Plot->GarageLevel },
				FUpgrade{ TEXT("Launder"), LOCTEXT("UpLaunder", "Laundering machines"), Plot->LaunderLevel }, FUpgrade{ TEXT("Fence"), LOCTEXT("UpFence", "Yard fence"), Plot->FenceLevel } })
			{
				const FName Id(Up.Id);
				const int32 Price = Plot->GetUpgradePrice(Id);
				TSharedRef<SHorizontalBox> Line = SNew(SHorizontalBox);
				Root->AddSlot().AutoHeight().Padding(0, 3)[Line];
				Line->AddSlot().AutoWidth().VAlign(VAlign_Center)[SNew(SBox).WidthOverride(230.f)[MakeMenuText(FText::Format(LOCTEXT("UpLine", "{0}: level {1}"), Up.Name, Up.Level), 13)]];
				if (Price > 0)
				{
					Line->AddSlot().AutoWidth()[MakeButton(FText::Format(LOCTEXT("UpBuy", "Upgrade: {0}"), FText::AsNumber(Price)), [Act, Id]() { Act(ELOPlotAction::Upgrade, Id); })];
				}
				else
				{
					Line->AddSlot().AutoWidth().VAlign(VAlign_Center)[MakeMenuText(LOCTEXT("UpMax", "full"), 11, WorldDimText)];
				}
			}
			BuildSecurity(Root, Plot);
			if (Plot->OwnerName == PS->GetPlayerName())
			{
				Root->AddSlot().AutoHeight().Padding(0, 10, 0, 3)[MakeButton(Plot->bShared ? LOCTEXT("MakePrivate", "Make it private") : LOCTEXT("MakeShared", "Share with party and clan"), [Act]() { Act(ELOPlotAction::ToggleShared); })];
			}
			for (TActorIterator<ALOPlayerState> It(Controller->GetWorld()); It; ++It)
			{
				const FString Name = It->GetPlayerName();
				if (*It != PS && PS->IsAlly(*It) && Name != Plot->OwnerName)
				{
					Root->AddSlot().AutoHeight().Padding(0, 3)[MakeButton(FText::Format(LOCTEXT("PlotGive", "Hand over to {0}"), FText::FromString(Name)), [Act, Name]() { Act(ELOPlotAction::Transfer, NAME_None, Name); })];
				}
			}
			// Two clicks, so a slip cannot demolish a base.
			Root->AddSlot().AutoHeight().Padding(0, 3)[MakeButton(bConfirmSell ? LOCTEXT("PlotSellSure", "Click again to demolish and sell for half") : LOCTEXT("PlotSell", "Demolish and sell"), [this, Act]()
			{
				if (bConfirmSell)
				{
					Act(ELOPlotAction::Sell);
				}
				bConfirmSell = !bConfirmSell;
				Rebuild();
			})];
		}
		else
		{
			Root->AddSlot().AutoHeight().Padding(0, 4)[LOStyle::Chip(TEXT("Lock"), FText::Format(LOCTEXT("PlotDefence", "DOOR DEFENCE {0}"), Plot->GetDefence()), LOStyle::Accent)];
		}
	}
	Root->AddSlot().AutoHeight().Padding(0, 12, 0, 0)[MakeButton(LOCTEXT("Leave", "Leave"), [this]() { Controller->SetPage(ELOMenuPage::None); })];
}

void SLOMenu::BuildHousePlan(TSharedRef<SVerticalBox> Root)
{
	const ALOPlayerState* PS = Controller->GetPlayerState<ALOPlayerState>();
	const ALOPlot* Plot = PS->ViewedPlot;
	if (!Plot)
	{
		return;
	}
	auto Act = [this](ELOPlotAction Action, FName Arg) { Controller->ServerPlot(uint8(Action), Arg, FGuid(), FString()); };
	static const TCHAR* TierNames[] = { TEXT("TENT"), TEXT("TENT"), TEXT("QUONSET HUT"), TEXT("BUNKER") };
	TSharedRef<SHorizontalBox> Head = SNew(SHorizontalBox);
	Root->AddSlot().AutoHeight()[Head];
	Head->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, 14, 0)[LOStyle::HeadingText(LOCTEXT("PlanTitle", "HOUSE PLAN"), 24, LOStyle::Accent)];
	Head->AddSlot().AutoWidth().VAlign(VAlign_Center)[LOStyle::Chip(TEXT("House"), FText::Format(LOCTEXT("PlanTier", "{0}  T{1}"), FText::FromString(TierNames[FMath::Clamp(Plot->Tier, 0, 3)]), Plot->Tier), LOStyle::Text)];
	Root->AddSlot().AutoHeight().Padding(0, 4, 0, 8)[LOStyle::Label(PS->bPlotManaged
		? LOCTEXT("PlanHelp", "Slot crates from your bag to build them into the house. Click a slotted crate to take it back out. Bigger houses have more slots.")
		: LOCTEXT("PlanLook", "Only the owner or a clan admin can change the plan."), 11, LOStyle::Dim)];
	Root->AddSlot().AutoHeight().Padding(0, 0, 0, 8)[LOStyle::Hazard(4.f)];

	// Each section: its slots in a row, then the crates you carry that fit it.
	for (const ELOPlanSlot Section : { ELOPlanSlot::Furniture, ELOPlanSlot::Container, ELOPlanSlot::Rack })
	{
		const int32 Slots = LOPlan::Slots(Plot->Tier, Section);
		TSharedRef<SHorizontalBox> Title = SNew(SHorizontalBox);
		Root->AddSlot().AutoHeight().Padding(0, 6, 0, 4)[Title];
		Title->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, 10, 0)[LOStyle::HeadingText(LOPlan::SlotName(Section), 16, LOStyle::Text)];
		Title->AddSlot().AutoWidth().VAlign(VAlign_Center)[LOStyle::Label(FText::Format(LOCTEXT("PlanCount", "{0}/{1}"), LOPlan::Count(Plot->Plan, Section), Slots), 13, LOStyle::Dim)];
		TSharedRef<SHorizontalBox> Row = SNew(SHorizontalBox);
		Root->AddSlot().AutoHeight()[Row];
		int32 Used = 0;
		for (int32 Index = 0; Index < Plot->Plan.Num(); ++Index)
		{
			const FLOPlanCrate* Crate = LOPlan::Find(Plot->Plan[Index]);
			if (!Crate || Crate->Slot != Section)
			{
				continue;
			}
			++Used;
			const FName Id = Plot->Plan[Index];
			const FLOItemRow* Item = ULOGameSettings::FindItem(Id);
			const FName SlotArg(*FString::FromInt(Index));
			Row->AddSlot().AutoWidth().Padding(0, 0, 6, 0)[SNew(SBox).WidthOverride(150.f)
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight()[LOStyle::ItemTile(Id, Item ? Item->DisplayName : FText::FromName(Id), FText::GetEmpty(), LOStyle::Rarity(Item ? Item->Tier : 1), 96.f,
					[Act, SlotArg]() { Act(ELOPlotAction::PullCrate, SlotArg); })]
				+ SVerticalBox::Slot().AutoHeight().Padding(0, 2)[LOStyle::Label(LOPlan::Describe(Id), 10, FLinearColor(0.55f, 1.f, 0.5f))]
			]];
		}
		for (; Used < Slots; ++Used)
		{
			Row->AddSlot().AutoWidth().Padding(0, 0, 6, 0)[SNew(SBox).WidthOverride(96.f).HeightOverride(96.f)[LOStyle::Card(SNew(SBox).HAlign(HAlign_Center).VAlign(VAlign_Center)[LOStyle::Label(LOCTEXT("PlanEmpty", "EMPTY"), 10, LOStyle::Dim)], LOStyle::Field, 4.f)]];
		}
		if (!PS->bPlotManaged)
		{
			continue;
		}
		TSet<FName> Seen;
		TSharedRef<SHorizontalBox> Carry = SNew(SHorizontalBox);
		for (const FLOItemInstance& Have : PS->Inventory.Items)
		{
			const FLOPlanCrate* Crate = LOPlan::Find(Have.ItemId);
			if (!Crate || Crate->Slot != Section || Seen.Contains(Have.ItemId))
			{
				continue;
			}
			Seen.Add(Have.ItemId);
			const FName Id = Have.ItemId;
			const FLOItemRow* Item = ULOGameSettings::FindItem(Id);
			Carry->AddSlot().AutoWidth().Padding(0, 0, 6, 0)[LOStyle::SlantButton(FText::Format(LOCTEXT("PlanFit", "Slot {0} ({1}) x{2}"), Item ? Item->DisplayName : FText::FromName(Id), LOPlan::Describe(Id), PS->Inventory.Count(Id)),
				[Act, Id]() { Act(ELOPlotAction::FitCrate, Id); }, false, 13, TEXT("Crate"))];
		}
		if (!Seen.IsEmpty())
		{
			Root->AddSlot().AutoHeight().Padding(0, 6, 0, 0)[Carry];
		}
	}
	Root->AddSlot().AutoHeight().Padding(0, 10, 0, 0)[LOStyle::Label(LOCTEXT("PlanBuy", "Crates are sold in Logistics, under Home."), 11, LOStyle::Dim)];
	Root->AddSlot().AutoHeight().Padding(0, 12, 0, 0)[MakeButton(LOCTEXT("Leave", "Leave"), [this]() { Controller->SetPage(ELOMenuPage::None); })];
}

void SLOMenu::BuildSecurity(TSharedRef<SVerticalBox> Root, const ALOPlot* Plot)
{
	const ALOPlayerState* PS = Controller->GetPlayerState<ALOPlayerState>();
	auto Act = [this](ELOPlotAction Action, FName Arg) { Controller->ServerPlot(uint8(Action), Arg, FGuid(), FString()); };
	const int32 Fuses = LOBase::FuseDefence(Plot->Fuses);
	const int32 Slots = LOBase::FuseSlots(Plot->Tier);

	Root->AddSlot().AutoHeight().Padding(0, 14, 0, 4)[LOStyle::Hazard(4.f)];
	TSharedRef<SHorizontalBox> Head = SNew(SHorizontalBox);
	Root->AddSlot().AutoHeight().Padding(0, 4)[Head];
	Head->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, 14, 0)[LOStyle::HeadingText(LOCTEXT("SecTitle", "SECURITY SYSTEM"), 20, LOStyle::Accent)];
	Head->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, 8, 0)[LOStyle::Chip(TEXT("Lock"), FText::Format(LOCTEXT("SecTotal", "DEFENCE {0}"), Plot->GetDefence()), LOStyle::Text)];
	Head->AddSlot().AutoWidth().VAlign(VAlign_Center)[LOStyle::Label(FText::Format(LOCTEXT("SecSplit", "door {0} + fuses {1}"), LOBase::DoorDefence(Plot->DoorLevel), Fuses), 11, LOStyle::Dim)];
	Root->AddSlot().AutoHeight().Padding(0, 2, 0, 6)[LOStyle::Label(LOCTEXT("SecHelp", "Raiders must bring breaching equal to the defence. Fuses add to it: T1 +1, T2 +2, T3 +3, red +5 (one per box). Click a fitted fuse to pull it."), 11, LOStyle::Dim)];

	// The box: fitted fuses, then empty sockets.
	TSharedRef<SHorizontalBox> Box = SNew(SHorizontalBox);
	Root->AddSlot().AutoHeight().Padding(0, 4)[Box];
	for (int32 Slot = 0; Slot < Slots; ++Slot)
	{
		TSharedRef<SWidget> Cell = SNullWidget::NullWidget;
		if (Plot->Fuses.IsValidIndex(Slot))
		{
			const FName Id = Plot->Fuses[Slot];
			const FLOItemRow* Row = ULOGameSettings::FindItem(Id);
			const FName SlotArg(*FString::FromInt(Slot));
			Cell = LOStyle::ItemTile(Id, Row ? Row->DisplayName : FText::FromName(Id), FText::Format(LOCTEXT("SecPlus", "+{0}"), Row ? Row->Defence : 0), LOStyle::Rarity(Row ? Row->Tier : 0), 86.f,
				[Act, SlotArg]() { Act(ELOPlotAction::PullFuse, SlotArg); });
		}
		else
		{
			Cell = SNew(SBox).WidthOverride(86.f).HeightOverride(86.f)[LOStyle::Card(SNew(SBox).HAlign(HAlign_Center).VAlign(VAlign_Center)[LOStyle::Label(LOCTEXT("SecEmpty", "EMPTY"), 10, LOStyle::Dim)], LOStyle::Field, 4.f)];
		}
		Box->AddSlot().AutoWidth().Padding(0, 0, 6, 0)[Cell];
	}

	// Fuses you carry, one button each kind.
	TSet<FName> Seen;
	TSharedRef<SHorizontalBox> Carry = SNew(SHorizontalBox);
	for (const FLOItemInstance& Item : PS->Inventory.Items)
	{
		const FLOItemRow* Row = ULOGameSettings::FindItem(Item.ItemId);
		if (!Row || Row->Defence <= 0 || Seen.Contains(Item.ItemId))
		{
			continue;
		}
		Seen.Add(Item.ItemId);
		const FName Id = Item.ItemId;
		Carry->AddSlot().AutoWidth().Padding(0, 0, 6, 0)[LOStyle::SlantButton(FText::Format(LOCTEXT("SecFit", "Fit {0} (+{1}) x{2}"), Row->DisplayName, Row->Defence, PS->Inventory.Count(Id)), [Act, Id]() { Act(ELOPlotAction::FitFuse, Id); }, false, 14, TEXT("Cell"))];
	}
	Root->AddSlot().AutoHeight().Padding(0, 6, 0, 0)[Seen.IsEmpty() ? LOStyle::Label(LOCTEXT("SecNone", "You carry no fuses. Buy them in Logistics (Kit), or find a red fuse in a gold key room."), 11, LOStyle::Dim) : StaticCastSharedRef<SWidget>(Carry)];
}

void SLOMenu::BuildKeyBox(TSharedRef<SVerticalBox> Root, const ALOPlot* Plot)
{
	const ALOPlayerState* PS = Controller->GetPlayerState<ALOPlayerState>();
	auto Act = [this](ELOPlotAction Action, FName Arg) { Controller->ServerPlot(uint8(Action), Arg, FGuid(), FString()); };
	const int32 Slots = LOBase::KeySlots(Plot->GarageLevel);
	TSharedRef<SHorizontalBox> Head = SNew(SHorizontalBox);
	Root->AddSlot().AutoHeight().Padding(0, 0, 0, 4)[Head];
	Head->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, 14, 0)[LOStyle::HeadingText(LOCTEXT("KeyTitle", "KEY BOX"), 18, LOStyle::Accent)];
	Head->AddSlot().AutoWidth().VAlign(VAlign_Center)[LOStyle::Label(FText::Format(LOCTEXT("KeyCount", "{0}/{1}"), Plot->KeyBox.Num(), Slots), 14, LOStyle::Text)];
	Root->AddSlot().AutoHeight().Padding(0, 0, 0, 6)[LOStyle::Label(LOCTEXT("KeyHelp", "File vehicle papers here and anyone who may use this house can take that vehicle out. Click papers to take them back."), 11, LOStyle::Dim)];
	TSharedRef<SHorizontalBox> Box = SNew(SHorizontalBox);
	Root->AddSlot().AutoHeight().Padding(0, 2)[Box];
	for (int32 Slot = 0; Slot < Slots; ++Slot)
	{
		TSharedRef<SWidget> Cell = SNullWidget::NullWidget;
		if (Plot->KeyBox.IsValidIndex(Slot))
		{
			const FName Vehicle = Plot->KeyBox[Slot];
			const FLOItemRow* Row = ULOGameSettings::FindItem(LOBase::PapersFor(Vehicle));
			Cell = LOStyle::ItemTile(LOBase::PapersFor(Vehicle), Row ? Row->DisplayName : FText::FromName(Vehicle), FText::GetEmpty(), LOStyle::Rarity(Row ? Row->Tier : 1), 80.f,
				[Act, Vehicle]() { Act(ELOPlotAction::KeyOut, Vehicle); });
		}
		else
		{
			Cell = SNew(SBox).WidthOverride(80.f).HeightOverride(80.f)[LOStyle::Card(SNew(SBox).HAlign(HAlign_Center).VAlign(VAlign_Center)[LOStyle::Label(LOCTEXT("KeyEmpty", "EMPTY"), 10, LOStyle::Dim)], LOStyle::Field, 4.f)];
		}
		Box->AddSlot().AutoWidth().Padding(0, 0, 6, 0)[Cell];
	}
	TSharedRef<SHorizontalBox> Carry = SNew(SHorizontalBox);
	for (const FLOItemInstance& Item : PS->Inventory.Items)
	{
		const FLOItemRow* Row = LOBase::VehicleForPapers(Item.ItemId).IsNone() ? nullptr : ULOGameSettings::FindItem(Item.ItemId);
		if (Row)
		{
			const FName Id = Item.ItemId;
			Carry->AddSlot().AutoWidth().Padding(0, 0, 6, 0)[LOStyle::SlantButton(FText::Format(LOCTEXT("KeyFile", "File {0}"), Row->DisplayName), [Act, Id]() { Act(ELOPlotAction::KeyIn, Id); }, false, 14, TEXT("Vehicle"))];
		}
	}
	Root->AddSlot().AutoHeight().Padding(0, 6, 0, 0)[Carry];
	bool bOut = false;
	for (TActorIterator<ALOVehicle> It(Controller->GetWorld()); It; ++It)
	{
		bOut |= It->OwnerName == PS->GetPlayerName();
	}
	if (bOut)
	{
		Root->AddSlot().AutoHeight().Padding(0, 6, 0, 0)[LOStyle::SlantButton(LOCTEXT("KeyRetrieve", "Retrieve my vehicle (its trunk is left where it stands)"), [Act]() { Act(ELOPlotAction::Retrieve, NAME_None); }, false, 14, TEXT("Wrench"))];
	}
	Root->AddSlot().AutoHeight().Padding(0, 10, 0, 8)[LOStyle::Hazard(4.f)];
}

void SLOMenu::BuildTransfer(TSharedRef<SVerticalBox> Root, const FText& Title, const FText& Help, const FLOInventoryData& Other, TFunction<void(const FGuid&, bool)> Move)
{
	const ALOPlayerState* PS = Controller->GetPlayerState<ALOPlayerState>();
	Root->AddSlot().AutoHeight()[MakeMenuText(Title, 20)];
	Root->AddSlot().AutoHeight().Padding(0, 4, 0, 12)[MakeMenuText(Help, 10, WorldDimText)];
	Root->AddSlot().AutoHeight()
	[
		SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth().Padding(0, 0, 24, 0)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight()[MakeMenuText(LOCTEXT("Carried", "CARRIED"), 12)]
			+ SVerticalBox::Slot().AutoHeight()[MakeGrid(PS->Inventory, [Move](const FGuid& Id) { Move(Id, true); })]
		]
		+ SHorizontalBox::Slot().AutoWidth()
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight()[MakeMenuText(LOCTEXT("Inside", "INSIDE"), 12)]
			+ SVerticalBox::Slot().AutoHeight()[MakeGrid(Other, [Move](const FGuid& Id) { Move(Id, false); })]
		]
	];
	Root->AddSlot().AutoHeight().Padding(0, 14, 0, 0)[MakeButton(LOCTEXT("Close", "Close"), [this]() { Controller->SetPage(ELOMenuPage::None); })];
}

void SLOMenu::BuildStorage(TSharedRef<SVerticalBox> Root)
{
	const ALOPlayerState* PS = Controller->GetPlayerState<ALOPlayerState>();
	BuildTransfer(Root, LOCTEXT("StorageTitle", "BASE STORAGE"), LOCTEXT("StorageHelp", "Click an item to move it across. Anyone this base is shared with can use it."), PS->PlotStorage,
		[this](const FGuid& Id, bool bStore) { Controller->ServerPlot(uint8(bStore ? ELOPlotAction::Store : ELOPlotAction::Take), NAME_None, Id, FString()); });
}

void SLOMenu::BuildTrunk(TSharedRef<SVerticalBox> Root)
{
	if (ALOVehicle* Vehicle = Controller->TrunkVehicle.Get())
	{
		BuildTransfer(Root, LOCTEXT("TrunkTitle", "TRUNK"), LOCTEXT("TrunkHelp", "Hot goods only. Extract with the vehicle close by and the whole trunk comes with you."), Vehicle->Trunk,
			[this, Vehicle = TWeakObjectPtr<ALOVehicle>(Vehicle)](const FGuid& Id, bool bStore) { if (Vehicle.IsValid()) { Controller->ServerTrunk(Vehicle.Get(), Id, bStore); } });
	}
}

bool SLOMenu::IsLootSearching(const AActor* Source, const FLOInventoryData& Contents) const
{
	// Opening can arrive before the contents do: a new container, or one opened under a second ago, that still looks empty.
	return Contents.Items.IsEmpty() && (LootShown.Get() != Source || FPlatformTime::Seconds() - LootOpenedAt < 1.0);
}

void SLOMenu::BuildLoot(TSharedRef<SVerticalBox> Root)
{
	const ALOPlayerState* PS = Controller->GetPlayerState<ALOPlayerState>();
	const ALOInteractableActor* Source = Cast<ALOInteractableActor>(Controller->LootSource.Get());
	const FLOInventoryData* Contents = Source ? Source->GetLootContents() : nullptr;
	if (!PS || !Contents)
	{
		return;
	}
	const bool bSearching = IsLootSearching(Source, *Contents);
	if (LootShown.Get() != Source)
	{
		LootShown = Controller->LootSource;
		LootOpenedAt = FPlatformTime::Seconds();
	}
	const TWeakObjectPtr<AActor> Weak = Controller->LootSource;
	auto Move = [this, Weak](const FGuid& Id, bool bStore) { if (Weak.IsValid()) { Controller->ServerLoot(Weak.Get(), Id, bStore); } };
	const FText Title = Source->GetInteractTitle();
	Root->AddSlot().AutoHeight()[LOStyle::PageTitle(Title.IsEmpty() ? LOCTEXT("LootTitle", "Loot") : Title, LOCTEXT("LootKick", "Search"), 30)];
	Root->AddSlot().AutoHeight().Padding(0, 4, 0, 12)[MakeMenuText(LOCTEXT("LootHelp", "Click an item to move it across. What you leave stays here. Orange is contested until you extract."), 10, WorldDimText)];
	Root->AddSlot().AutoHeight()
	[
		SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth().Padding(0, 0, 24, 0)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 4)[MakeMenuText(Title.IsEmpty() ? LOCTEXT("Inside", "INSIDE") : FText::FromString(Title.ToString().ToUpper()), 12)]
			+ SVerticalBox::Slot().AutoHeight()
			[
				Contents->Items.IsEmpty()
				? StaticCastSharedRef<SWidget>(SNew(SBox).WidthOverride(200.f).Padding(0, 10)[MakeMenuText(bSearching ? LOCTEXT("LootSearching", "Searching...") : LOCTEXT("LootEmpty", "Nothing left."), 12, WorldDimText)])
				: MakeGrid(*Contents, [Move](const FGuid& Id) { Move(Id, false); })
			]
		]
		+ SHorizontalBox::Slot().AutoWidth()
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 4)[MakeMenuText(LOCTEXT("Carried", "CARRIED"), 12)]
			+ SVerticalBox::Slot().AutoHeight()[MakeGrid(PS->Inventory, [Move](const FGuid& Id) { Move(Id, true); })]
		]
	];
	TSharedRef<SHorizontalBox> Buttons = SNew(SHorizontalBox);
	Root->AddSlot().AutoHeight().Padding(0, 14, 0, 0)[Buttons];
	if (!Contents->Items.IsEmpty())
	{
		Buttons->AddSlot().AutoWidth().Padding(0, 0, 10, 0)[SNew(SBox).WidthOverride(180.f)[MakeButton(LOCTEXT("LootAll", "Take all"), [this, Weak]() { if (Weak.IsValid()) { Controller->ServerLootAll(Weak.Get()); } })]];
	}
	Buttons->AddSlot().AutoWidth()[SNew(SBox).WidthOverride(180.f)[MakeButton(LOCTEXT("Close", "Close"), [this]() { Controller->SetPage(ELOMenuPage::None); })]];
}

void SLOMenu::BuildWorkshop(TSharedRef<SVerticalBox> Root)
{
	const ALOPlayerState* PS = Controller->GetPlayerState<ALOPlayerState>();
	const int32 Level = PS->ViewedPlot ? PS->ViewedPlot->WorkshopLevel : 0;
	Root->AddSlot().AutoHeight()[MakeMenuText(FText::Format(LOCTEXT("WorkTitle", "WORKSHOP LEVEL {0}"), Level), 20)];
	Root->AddSlot().AutoHeight().Padding(0, 4, 0, 12)[MakeMenuText(LOCTEXT("WorkHelp", "Uses materials from the base storage and puts the result back there. It keeps going while you are away."), 10, WorldDimText)];
	auto ItemName = [](FName Id)
	{
		const FLOItemRow* Row = ULOGameSettings::FindItem(Id);
		return Row ? Row->DisplayName.ToString() : Id.ToString();
	};
	for (const FLORecipe& Recipe : ULOGameSettings::Get().Recipes)
	{
		TArray<FString> Needs;
		for (const FLOLootEntry& Input : Recipe.Inputs)
		{
			Needs.Add(FString::Printf(TEXT("%s %d/%d"), *ItemName(Input.ItemId), PS->PlotStorage.Count(Input.ItemId), Input.MinQuantity));
		}
		const FName Id = Recipe.Id;
		const bool bOpen = Recipe.Unlock.IsNone() || PS->Unlocks.Contains(Recipe.Unlock);
		const bool bCan = Level >= Recipe.WorkshopLevel && bOpen;
		TSharedRef<SHorizontalBox> Line = SNew(SHorizontalBox);
		Root->AddSlot().AutoHeight().Padding(0, 3)[Line];
		Line->AddSlot().AutoWidth()[SNew(SBox).WidthOverride(230.f)
			[MakeButton(bCan ? FText::FromString(FString::Printf(TEXT("%s x%d"), *ItemName(Recipe.OutputId), Recipe.OutputQuantity)) : FText::Format(bOpen ? LOCTEXT("WorkNeed", "{0} (level {1})") : LOCTEXT("WorkLocked", "{0} (locked)"), FText::FromString(ItemName(Recipe.OutputId)), Recipe.WorkshopLevel),
				[this, Id]() { Controller->ServerPlot(uint8(ELOPlotAction::Craft), Id, FGuid(), FString()); })]];
		Line->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(10, 0, 0, 0)[MakeMenuText(FText::FromString(FString::Printf(TEXT("%s   %ds"), *FString::Join(Needs, TEXT(", ")), FMath::RoundToInt(Recipe.Seconds))), 11, WorldDimText)];
	}
	for (const FString& Job : PS->PlotJobs)
	{
		FString Id, Left;
		Job.Split(TEXT(":"), &Id, &Left);
		const FLORecipe* Recipe = ULOGameSettings::FindRecipe(FName(*Id));
		Root->AddSlot().AutoHeight().Padding(0, 6, 0, 0)[MakeMenuText(FText::FromString(FString::Printf(TEXT("Making %s: %s"), Recipe ? *ItemName(Recipe->OutputId) : *Id, Left == TEXT("0") ? TEXT("done, storage full") : *(Left + TEXT("s")))), 12, FLinearColor(0.6f, 1.f, 0.7f))];
	}
	Root->AddSlot().AutoHeight().Padding(0, 12, 0, 0)[MakeButton(LOCTEXT("Close", "Close"), [this]() { Controller->SetPage(ELOMenuPage::None); })];
}

void SLOMenu::BuildVehicles(TSharedRef<SVerticalBox> Root)
{
	const ALOPlayerState* PS = Controller->GetPlayerState<ALOPlayerState>();
	// At a house garage (no motor pool close by) the page shows the key box.
	const APawn* Me = Controller->GetPawn();
	bool bAtPool = false;
	for (TActorIterator<ALOMotorPool> It(Controller->GetWorld()); It; ++It)
	{
		bAtPool |= Me && FVector::Dist(Me->GetActorLocation(), It->GetActorLocation()) < 600.f;
	}
	const ALOPlot* Garage = !bAtPool && PS->ViewedPlot && PS->ViewedPlot->GarageLevel > 0 ? PS->ViewedPlot.Get() : nullptr;
	Root->AddSlot().AutoHeight()[MakeMenuText(Garage ? LOCTEXT("GarTitle", "GARAGE") : LOCTEXT("VehTitle", "VEHICLES"), 20)];
	Root->AddSlot().AutoHeight().Padding(0, 4, 0, 12)[MakeMenuText(FText::Format(LOCTEXT("VehHelp", "One on the road at a time. Scrip: {0}"), FText::AsNumber(PS->Currency)), 10, WorldDimText)];
	if (Garage)
	{
		BuildKeyBox(Root, Garage);
	}
	for (const FLOVehicleRow& Row : ULOGameSettings::Get().Vehicles)
	{
		const FName Id = Row.Id;
		const bool bFiled = Garage && Garage->KeyBox.Contains(Id);
		const bool bOwned = Row.Price <= 0 || PS->Vehicles.Contains(Id) || bFiled;
		if (Row.bSpecial || (Garage && !bOwned))
		{
			continue;
		}
		TSharedRef<SHorizontalBox> Line = SNew(SHorizontalBox);
		Root->AddSlot().AutoHeight().Padding(0, 3)[Line];
		Line->AddSlot().AutoWidth()[SNew(SBox).WidthOverride(250.f)[MakeButton(FText::Format(Row.Price <= 0 ? LOCTEXT("VehRent", "Rent {0}: free") : bFiled ? LOCTEXT("VehKeyBox", "Take out {0} (key box)") : bOwned ? LOCTEXT("VehCall", "Bring out {0}") : Row.Unlock.IsNone() || PS->Unlocks.Contains(Row.Unlock) ? LOCTEXT("VehBuy", "Buy {0}: {1}") : LOCTEXT("VehLocked", "{0} (unlock first)"), Row.DisplayName, FText::AsNumber(Row.Price)),
			[this, Id, bOwned]() { Controller->ServerVehicle(Id, !bOwned); })]];
		Line->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(10, 0, 0, 0)[MakeMenuText(FText::Format(LOCTEXT("VehStats", "{0} km/h, {1} seats, trunk {2}x{3}"), FText::AsNumber(FMath::RoundToInt(Row.MaxSpeed * 0.036f)), Row.Seats, Row.TrunkSize.X, Row.TrunkSize.Y), 11, WorldDimText)];
	}
	Root->AddSlot().AutoHeight().Padding(0, 12, 0, 0)[MakeButton(LOCTEXT("Close", "Close"), [this]() { Controller->SetPage(ELOMenuPage::None); })];
}

TSharedRef<SWidget> SLOMenu::MakeWorldMap(bool bShowHere)
{
	constexpr float MapW = 980.f, MapH = 480.f;
	TSharedRef<SConstraintCanvas> Canvas = SNew(SConstraintCanvas);
	auto Place = [&Canvas](FVector2D At, FVector2D Size, TSharedRef<SWidget> Widget)
	{
		Canvas->AddSlot().Anchors(FAnchors(0.f)).Alignment(FVector2D::ZeroVector).Offset(FMargin(At.X, At.Y, Size.X, Size.Y))[Widget];
	};
	auto Block = [&Place](FVector2D At, FVector2D Size, FLinearColor Color)
	{
		Place(At, Size, SNew(SImage).Image(FCoreStyle::Get().GetBrush("WhiteBrush")).ColorAndOpacity(Color));
	};
	// Flat field-chart look: slate water, sand land, olive roads, faint grid.
	Block(FVector2D(0, 0), FVector2D(MapW, MapH), FLinearColor(0.07f, 0.13f, 0.14f));
	for (int32 X = 49; X < MapW; X += 49) { Block(FVector2D(X, 0), FVector2D(1, MapH), FLinearColor(1, 1, 1, 0.04f)); }
	for (int32 Y = 48; Y < MapH; Y += 48) { Block(FVector2D(0, Y), FVector2D(MapW, 1), FLinearColor(1, 1, 1, 0.04f)); }
	Block(FVector2D(20, 20), FVector2D(MapW - 40, MapH - 40), FLinearColor(0.5f, 0.42f, 0.26f));
	Block(FVector2D(28, 28), FVector2D(MapW - 56, MapH - 56), FLinearColor(0.62f, 0.55f, 0.38f));
	// River and the two roads that tie the region together
	Block(FVector2D(0, 235), FVector2D(MapW, 22), FLinearColor(0.07f, 0.13f, 0.14f));
	Block(FVector2D(480, 90), FVector2D(10, 310), FLinearColor(0.16f, 0.16f, 0.1f));
	Block(FVector2D(160, 115), FVector2D(680, 10), FLinearColor(0.16f, 0.16f, 0.1f));
	// Bridges over the river, the only ways across.
	Block(FVector2D(474, 230), FVector2D(22, 32), FLinearColor(0.3f, 0.3f, 0.24f));

	const FString Here = Controller->GetWorld()->GetMapName();
	for (const FLOTravelDestination& Site : ULOGameSettings::Get().Destinations)
	{
		const FName Id = Site.Id;
		if (Id == TEXT("BlackPerch"))
		{
			continue;  // retired: the safe area is part of the main map now (FOB Bravo and Bravo Town)
		}
		const bool bHere = bShowHere && !Site.MapName.IsEmpty() && Here.EndsWith(Site.MapName);
		const bool bCrime = Id == TEXT("RavensGate");
		const bool bHome = Id == TEXT("Outskirts");
		const FVector2D At = bCrime ? FVector2D(640, 60) : bHome ? FVector2D(40, 285) : FVector2D(60, 50);
		const FVector2D Size = bHome ? FVector2D(900, 170) : FVector2D(290, 150);
		const FLinearColor Color = bCrime ? FLinearColor(0.32f, 0.07f, 0.03f, 0.92f) : bHome ? FLinearColor(0.08f, 0.12f, 0.05f, 0.92f) : FLinearColor(0.16f, 0.13f, 0.06f, 0.92f);
		Block(At - FVector2D(3, 3), Size + FVector2D(6, 6), bHere ? LOStyle::Accent : FLinearColor(0.02f, 0.02f, 0.015f));
		Block(At, Size, Color);
		Place(At + FVector2D(Size.X - 46, 10), FVector2D(34, 34), SNew(SImage).Image(LOStyle::Icon(bCrime ? "Skull" : bHome ? "House" : "Flag")).ColorAndOpacity(FLinearColor(1, 1, 1, 0.8f)));
		const FText Kind = bCrime ? LOCTEXT("MapCrime", "CRIME CITY. A different instance every visit.") : bHome ? LOCTEXT("MapHome", "LIVING AREAS. Shared by your whole\nserver, and they stay.") : LOCTEXT("MapStart", "START. Safe ground.");
		// Keep clear of the corner icon, and of the tier cards on the Outskirts.
		Place(At + FVector2D(14, 10), FVector2D(bHome ? 300.f : Size.X - 70, 60), SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight()[SNew(STextBlock).Text(Site.DisplayName.ToUpper()).Font(LOStyle::Heading(Site.DisplayName.ToString().Len() > 12 && !bHome ? 21 : 26)).ColorAndOpacity(LOStyle::Text)]
			+ SVerticalBox::Slot().AutoHeight()[MakeMenuText(Kind, 9, FLinearColor(1, 1, 1, 0.75f))]);
		if (bHome)
		{
			const FText Names[] = { LOCTEXT("T1", "TIER 1  Lowfield\nquiet, no raids"), LOCTEXT("T2", "TIER 2  Brickyards\ncontested"), LOCTEXT("T3", "TIER 3  The Ridge\nhard ground, best income") };
			for (int32 Tier = 0; Tier < 3; ++Tier)
			{
				const FVector2D Box = At + FVector2D(330 + Tier * 188, 14);
				Block(Box, FVector2D(178, 70), FLinearColor(0.1f + Tier * 0.14f, 0.24f - Tier * 0.06f, 0.1f));
				Place(Box + FVector2D(8, 8), FVector2D(164, 60), MakeMenuText(Names[Tier], 10));
			}
		}
		Place(At + FVector2D(14, Size.Y - 52), FVector2D(220, 40), bHere ? MakeMenuText(LOCTEXT("YouAreHere", "YOU ARE HERE"), 13, FLinearColor(0.5f, 1.f, 0.6f))
			: StaticCastSharedRef<SWidget>(MakeButton(LOCTEXT("MapGo", "Go here"), [this, Id]() { Controller->ServerTravelTo(Id); })));
	}
	return SNew(SBox).WidthOverride(MapW).HeightOverride(MapH)[Canvas];
}

void SLOMenu::BuildTravel(TSharedRef<SVerticalBox> Root)
{
	const ALOPlayerState* PS = Controller->GetPlayerState<ALOPlayerState>();
	Root->AddSlot().AutoHeight().Padding(0, 0, 0, 10)[MakeMenuText(PS->HomeWorld.IsEmpty() ? LOCTEXT("TravelTitle", "WHERE TO?") : FText::Format(LOCTEXT("TravelTitleHome", "WHERE TO?   Your server: {0}"), FText::FromString(PS->HomeWorld)), 20)];
	Root->AddSlot().AutoHeight()[MakeWorldMap(true)];
	Root->AddSlot().AutoHeight().Padding(0, 10, 0, 0)[MakeButton(LOCTEXT("Leave", "Leave"), [this]() { Controller->SetPage(ELOMenuPage::None); })];
}

void SLOMenu::BuildShiftOver(TSharedRef<SVerticalBox> Root)
{
	const ALOPlayerState* PS = Controller->GetPlayerState<ALOPlayerState>();
	Root->AddSlot().AutoHeight()[MakeMenuText(LOCTEXT("ShiftTitle", "SHIFT OVER"), 24, FLinearColor(0.3f, 0.6f, 1.f))];
	Root->AddSlot().AutoHeight().Padding(0, 8, 0, 12)[MakeMenuText(PS->HasSalary()
		? FText::Format(LOCTEXT("ShiftPay", "Salary waiting at any BLUEFOR duty terminal: {0} scrip and {1} items. Collect it before your next shift."), FText::AsNumber(PS->PendingSalary), FText::AsNumber(PS->PendingSalaryItems))
		: LOCTEXT("ShiftNoPay", "Nothing was confiscated, so there is no salary this time."), 13)];
	Root->AddSlot().AutoHeight()[MakeWorldMap(false)];
}

#undef LOCTEXT_NAMESPACE
