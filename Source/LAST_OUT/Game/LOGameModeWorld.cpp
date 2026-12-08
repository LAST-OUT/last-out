// LAST OUT - server rules for property, base raids, territory and vehicles.
//
// A move between a player's profile and the world store touches two files. The item always leaves its old place and
// is saved there first, so a crash in between can lose one item but never copy it.
#include "Game/LOGameMode.h"
#include "World/LOInfra.h"

#include "Engine/GameInstance.h"
#include "EngineUtils.h"
#include "Player/LOCharacter.h"
#include "Player/LOPlayerController.h"
#include "Player/LOPlayerState.h"
#include "Profile/LOProfile.h"
#include "Profile/LOSocial.h"
#include "World/LOBase.h"
#include "World/LOVehicle.h"
#include "World/LOWorldActors.h"

#define LOCTEXT_NAMESPACE "LastOut"

static void AddRecord(FLOProfile& Profile, FName Kind, int64 Amount, const FGuid& Id = FGuid::NewGuid())
{
	FLOTransaction& Record = Profile.Ledger.AddDefaulted_GetRef();
	Record.Id = Id;
	Record.Kind = Kind;
	Record.Amount = Amount;
}

bool ALOGameMode::AddMoney(ALOPlayerState* PS, int64 Amount, FName Kind, FString& OutError, bool bForce)
{
	return PS->Commit([&](FLOProfile& P, FLOInventoryData&)
	{
		if (P.Currency + Amount < 0)
		{
			OutError = TEXT("Not enough scrip.");
			return false;
		}
		P.Currency += Amount;
		AddRecord(P, Kind, Amount);
		return true;
	}, OutError, bForce);
}

ULOWorldSubsystem* ALOGameMode::GetWorldStore() const { return GetGameInstance()->GetSubsystem<ULOWorldSubsystem>(); }

void ALOGameMode::ViewPlot(ALOPlayerController* PC, ALOPlot* Plot)
{
	if (ALOPlayerState* PS = PC->GetPlayerState<ALOPlayerState>())
	{
		PS->ViewedPlot = Plot;
		RefreshPlotView(PS);
	}
}

void ALOGameMode::RefreshPlotView(ALOPlayerState* PS)
{
	ALOPlot* Plot = PS->ViewedPlot;
	const FLOPlotData* Data = Plot ? GetWorldStore()->FindPlot(Plot->PlotId) : nullptr;
	const FLOSocialData& Groups = GetGameInstance()->GetSubsystem<ULOSocialSubsystem>()->Get();
	const FString& Key = PS->GetProfile().PlayerKey;
	PS->bPlotUsable = Data && LOBase::CanUse(*Data, Key, Groups);
	PS->bPlotManaged = Data && LOBase::CanManage(*Data, Key, Groups);
	PS->PlotStorage.Size = Data ? LOBase::StorageSize(*Data) : LOBase::StorageSize(1);
	PS->PlotStorage.Items = PS->bPlotUsable ? Data->Storage : TArray<FLOItemInstance>();
	TArray<FString> Jobs;
	if (PS->bPlotUsable)
	{
		for (const FLOJob& Job : Data->Jobs)
		{
			Jobs.Add(FString::Printf(TEXT("%s:%d"), *Job.RecipeId.ToString(), FMath::Max(0, FMath::CeilToInt32((Job.Done - FDateTime::UtcNow()).GetTotalSeconds()))));
		}
	}
	PS->PlotJobs = MoveTemp(Jobs);
	PS->ForceNetUpdate();
}

void ALOGameMode::TickWorld()
{
	ULOWorldSubsystem* Store = GetWorldStore();
	if (!Store->IsOpen())
	{
		return;
	}
	const FDateTime Now = FDateTime::UtcNow();
	const bool bDue = Store->Get().Plots.ContainsByPredicate([&Now](const FLOPlotData& P) { return P.Jobs.ContainsByPredicate([&Now](const FLOJob& J) { return J.Done <= Now; }); });
	if (bDue)
	{
		FString Error;
		Store->Change([&Now](FLOWorldData& World)
		{
			bool bChanged = false;
			for (FLOPlotData& Plot : World.Plots)
			{
				bChanged |= LOBase::FinishJobs(Plot, Now);
			}
			return bChanged;
		}, Error);
	}
	for (TActorIterator<ALOPlayerState> It(GetWorld()); It; ++It)
	{
		if (!It->HasSession())
		{
			continue;
		}
		// Money owed from property that an admin sold while the owner was away.
		const FString Key = It->GetProfile().PlayerKey;
		if (const int64* Owed = Store->Get().Payouts.Find(Key))
		{
			const int64 Amount = *Owed;
			FString Error;
			if (Store->Change([&Key](FLOWorldData& World) { return World.Payouts.Remove(Key) > 0; }, Error))
			{
				AddMoney(*It, Amount, TEXT("Property"), Error, true);
			}
		}
		if (It->ViewedPlot)
		{
			RefreshPlotView(*It);
		}
		// Better districts open better gear.
		const FLOSocialData& Groups = GetGameInstance()->GetSubsystem<ULOSocialSubsystem>()->Get();
		int32 Best = 0;
		for (TActorIterator<ALOPlot> Plot(GetWorld()); Plot; ++Plot)
		{
			const FLOPlotData* Data = Store->FindPlot(Plot->PlotId);
			Best = Data && LOBase::CanUse(*Data, Key, Groups) ? FMath::Max(Best, Plot->Tier) : Best;
		}
		if (Best != It->GetProfile().HomeTier)
		{
			FString Error;
			It->Commit([Best](FLOProfile& P, FLOInventoryData&) { P.HomeTier = Best; return true; }, Error);
		}
	}
}

void ALOGameMode::PlotAction(ALOPlayerController* PC, uint8 RawAction, FName Arg, const FGuid& ItemId, const FString& Target)
{
	ALOPlayerState* PS = PC->GetPlayerState<ALOPlayerState>();
	ALOPlot* Plot = PS ? PS->ViewedPlot : nullptr;
	const ALOCharacter* Character = PC->GetPawn<ALOCharacter>();
	ULOWorldSubsystem* Store = GetWorldStore();
	if (!Plot || !Character || Character->IsDead() || !PS->IsProtectedSettler() || FVector::Dist(Character->GetActorLocation(), Plot->GetActorLocation()) > 2000.0)
	{
		return;
	}
	const FString Key = PS->GetProfile().PlayerKey;
	const FLOSocialData& Groups = GetGameInstance()->GetSubsystem<ULOSocialSubsystem>()->Get();
	const FLOPlotData* Data = Store->FindPlot(Plot->PlotId);
	const bool bUse = Data && LOBase::CanUse(*Data, Key, Groups);
	const bool bManage = Data && LOBase::CanManage(*Data, Key, Groups);
	const ELOPlotAction Action = ELOPlotAction(RawAction);
	const FName PlotId = Plot->PlotId;
	FString Error;
	bool bOk = false;
	auto ChangePlot = [&](TFunctionRef<bool(FLOPlotData&)> Mutate)
	{
		return Store->Change([&](FLOWorldData& World)
		{
			FLOPlotData* Found = World.Plots.FindByPredicate([PlotId](const FLOPlotData& P) { return P.PlotId == PlotId; });
			return Found && Mutate(*Found);
		}, Error);
	};

	switch (Action)
	{
	case ELOPlotAction::Buy:
	{
		const int32 Price = Plot->GetPrice();
		if (Data)
		{
			Error = TEXT("Already owned.");
		}
		else if (Store->Get().Plots.ContainsByPredicate([&Key](const FLOPlotData& P) { return P.OwnerKey == Key; }))
		{
			Error = TEXT("One plot each. Sell yours first.");
		}
		else if (AddMoney(PS, -Price, TEXT("Property"), Error, false))
		{
			bOk = Store->Change([&](FLOWorldData& World)
			{
				FLOPlotData& New = World.Plots.AddDefaulted_GetRef();
				New.PlotId = PlotId;
				New.OwnerKey = Key;
				New.Spent = Price;
				return true;
			}, Error);
			if (!bOk)
			{
				FString Ignored;
				AddMoney(PS, Price, TEXT("Property"), Ignored, true);
			}
		}
		break;
	}
	case ELOPlotAction::Upgrade:
	{
		const int32 Price = Plot->GetUpgradePrice(Arg);
		if (!bManage || Price <= 0)
		{
			Error = TEXT("Nothing to upgrade.");
		}
		else if (AddMoney(PS, -Price, TEXT("Property"), Error, false))
		{
			bOk = ChangePlot([&](FLOPlotData& P)
			{
				P.Spent += Price;
				int32& Level = Arg == TEXT("Door") ? P.DoorLevel : Arg == TEXT("Storage") ? P.StorageLevel : Arg == TEXT("Workshop") ? P.WorkshopLevel
					: Arg == TEXT("Launder") ? P.LaunderLevel : Arg == TEXT("Fence") ? P.FenceLevel : P.GarageLevel;
				++Level;
				return true;
			});
			if (!bOk)
			{
				FString Ignored;
				AddMoney(PS, Price, TEXT("Property"), Ignored, true);
			}
		}
		break;
	}
	case ELOPlotAction::ToggleShared:
		bOk = Data && Data->OwnerKey == Key && ChangePlot([](FLOPlotData& P) { P.bShared = !P.bShared; return true; });
		break;

	case ELOPlotAction::Sell:
		if (!bManage)
		{
			Error = TEXT("Only the owner or a clan admin can sell this.");
		}
		else if (!Data->Storage.IsEmpty() || !Data->Jobs.IsEmpty())
		{
			Error = TEXT("Empty the storage and the workshop first.");
		}
		else if (!Data->Plan.IsEmpty())
		{
			Error = TEXT("Take the crates out of the House Plan first.");
		}
		else
		{
			// Always paid to the owner, whoever sells. The next tick hands it over.
			bOk = Store->Change([&](FLOWorldData& World)
			{
				const int32 Index = World.Plots.IndexOfByPredicate([PlotId](const FLOPlotData& P) { return P.PlotId == PlotId; });
				if (Index == INDEX_NONE)
				{
					return false;
				}
				World.Payouts.FindOrAdd(World.Plots[Index].OwnerKey) += World.Plots[Index].Spent / 2;
				World.Plots.RemoveAt(Index);
				return true;
			}, Error);
		}
		break;

	case ELOPlotAction::Transfer:
		if (!bManage || !LOSocial::AreAllied(Groups, Data->OwnerKey, Target) || Target == Data->OwnerKey)
		{
			Error = TEXT("You can only pass it to someone in your party or clan.");
		}
		else if (Store->Get().Plots.ContainsByPredicate([&Target](const FLOPlotData& P) { return P.OwnerKey == Target; }))
		{
			Error = TEXT("They already have a plot.");
		}
		else
		{
			bOk = ChangePlot([&Target](FLOPlotData& P) { P.OwnerKey = Target; return true; });
		}
		break;

	case ELOPlotAction::Store:
	{
		const FLOItemInstance* Found = PS->Inventory.Find(ItemId);
		if (!bUse || !Found || Found->bContested || Found->bFactionIssue)
		{
			Error = TEXT("Only secured goods can be stored.");
			break;
		}
		const FLOItemInstance Item = *Found;
		FLOInventoryData Probe;
		Probe.Items = Data->Storage;
		Probe.Size = LOBase::StorageSize(*Data);
		if (!Probe.TryAdd(Item))
		{
			Error = TEXT("The storage is full.");
			break;
		}
		if (PS->Commit([&](FLOProfile&, FLOInventoryData& Inv) { return Inv.Items.RemoveAll([&](const FLOItemInstance& I) { return I.InstanceId == ItemId; }) == 1; }, Error))
		{
			bOk = ChangePlot([&](FLOPlotData& P) { P.Storage = Probe.Items; return true; });
			if (!bOk)
			{
				FString Ignored;
				PS->Commit([&](FLOProfile&, FLOInventoryData& Inv) { return Inv.TryAdd(Item); }, Ignored, true);
			}
		}
		break;
	}
	case ELOPlotAction::Take:
	{
		const FLOItemInstance* Found = bUse ? Data->Storage.FindByPredicate([&ItemId](const FLOItemInstance& I) { return I.InstanceId == ItemId; }) : nullptr;
		if (!Found)
		{
			break;
		}
		FLOItemInstance Item = *Found;
		FLOInventoryData Probe = PS->Inventory;
		if (!Probe.TryAdd(Item))
		{
			Error = TEXT("You have no room for that.");
			break;
		}
		if (ChangePlot([&](FLOPlotData& P) { return P.Storage.RemoveAll([&](const FLOItemInstance& I) { return I.InstanceId == ItemId; }) == 1; }))
		{
			bOk = PS->Commit([&](FLOProfile& P, FLOInventoryData& Inv)
			{
				FLOItemInstance Mine = Item;
				if (Mine.ExtractionId.IsValid())
				{
					// Lawful goods stay sellable for whoever takes them out. Kit items never become sellable.
					Mine.ExtractionId = FGuid::NewGuid();
					AddRecord(P, TEXT("Stash"), 0, Mine.ExtractionId);
				}
				return Inv.TryAdd(Mine);
			}, Error);
			if (!bOk)
			{
				ChangePlot([&](FLOPlotData& P) { P.Storage.Add(Item); return true; });
			}
		}
		break;
	}
	case ELOPlotAction::FitFuse:
	{
		// Arg is the fuse item id; it comes out of the inventory into the box.
		Error = !bManage ? FString(TEXT("Only the owner or a clan admin can change the security.")) : !Data ? FString(TEXT("Not owned.")) : LOBase::CanFitFuse(Data->Fuses, Arg, Plot->Tier);
		if (!Error.IsEmpty())
		{
			break;
		}
		const FName Fuse = Arg;
		if (PS->Commit([Fuse](FLOProfile&, FLOInventoryData& Inv) { return Inv.Consume(Fuse, 1); }, Error))
		{
			bOk = ChangePlot([Fuse](FLOPlotData& P) { P.Fuses.Add(Fuse); return true; });
			if (!bOk)
			{
				FString Ignored;
				PS->Commit([Fuse](FLOProfile&, FLOInventoryData& Inv) { return Inv.TryAdd(FLOItemInstance::Make(Fuse, 1, false)); }, Ignored, true);
			}
		}
		break;
	}
	case ELOPlotAction::PullFuse:
	{
		const int32 Slot = FCString::Atoi(*Arg.ToString());
		if (!bManage || !Data || !Data->Fuses.IsValidIndex(Slot))
		{
			Error = TEXT("No fuse there.");
			break;
		}
		const FName Fuse = Data->Fuses[Slot];
		FLOInventoryData Probe = PS->Inventory;
		if (!Probe.TryAdd(FLOItemInstance::Make(Fuse, 1, false)))
		{
			Error = TEXT("You have no room for that.");
			break;
		}
		if (ChangePlot([Slot](FLOPlotData& P) { if (!P.Fuses.IsValidIndex(Slot)) { return false; } P.Fuses.RemoveAt(Slot); return true; }))
		{
			bOk = PS->Commit([Fuse](FLOProfile&, FLOInventoryData& Inv) { return Inv.TryAdd(FLOItemInstance::Make(Fuse, 1, false)); }, Error);
		}
		break;
	}
	case ELOPlotAction::FitCrate:
	{
		// Arg is the crate item id; it comes out of the inventory into the plan.
		Error = !bManage ? FString(TEXT("Only the owner or a clan admin can change the House Plan.")) : !Data ? FString(TEXT("Not owned.")) : LOPlan::CanFit(Data->Plan, Arg, Plot->Tier);
		if (!Error.IsEmpty())
		{
			break;
		}
		const FName Crate = Arg;
		if (PS->Commit([Crate](FLOProfile&, FLOInventoryData& Inv) { return Inv.Consume(Crate, 1); }, Error))
		{
			bOk = ChangePlot([Crate](FLOPlotData& P) { P.Plan.Add(Crate); return true; });
			if (!bOk)
			{
				FString Ignored;
				PS->Commit([Crate](FLOProfile&, FLOInventoryData& Inv) { return Inv.TryAdd(FLOItemInstance::Make(Crate, 1, false)); }, Ignored, true);
			}
		}
		break;
	}
	case ELOPlotAction::PullCrate:
	{
		const int32 Slot = FCString::Atoi(*Arg.ToString());
		Error = !bManage ? FString(TEXT("Only the owner or a clan admin can change the House Plan.")) : !Data ? FString(TEXT("Not owned.")) : LOBase::CanPull(*Data, Slot);
		if (!Error.IsEmpty())
		{
			break;
		}
		const FName Crate = Data->Plan[Slot];
		FLOInventoryData Probe = PS->Inventory;
		if (!Probe.TryAdd(FLOItemInstance::Make(Crate, 1, false)))
		{
			Error = TEXT("You have no room for that.");
			break;
		}
		if (ChangePlot([Slot, Crate](FLOPlotData& P) { if (!P.Plan.IsValidIndex(Slot) || P.Plan[Slot] != Crate) { return false; } P.Plan.RemoveAt(Slot); return true; }))
		{
			bOk = PS->Commit([Crate](FLOProfile&, FLOInventoryData& Inv) { return Inv.TryAdd(FLOItemInstance::Make(Crate, 1, false)); }, Error);
		}
		break;
	}
	case ELOPlotAction::Craft:
		if (const FLORecipe* Recipe = ULOGameSettings::FindRecipe(Arg); Recipe && !Recipe->Unlock.IsNone() && !PS->Unlocks.Contains(Recipe->Unlock))
		{
			Error = TEXT("Unlock that recipe in the tree first.");
			break;
		}
		bOk = bUse && ChangePlot([&](FLOPlotData& P)
		{
			// A Field Lab nearby speeds the job up.
			return LOBase::StartJob(P, Arg, FDateTime::UtcNow(), Error, LOInfra::Has(Plot->InfraMask, ELOInfraKind::FieldLab) ? LOInfra::LabSpeed : 1.f);
		});
		break;

	case ELOPlotAction::TakeVehicle:
	{
		bOk = bUse && Plot->GarageLevel > 0;
		if (bOk)
		{
			const bool bKeyBox = Data->KeyBox.Contains(Arg);
			const FTransform Front(Plot->GetActorRotation(), Plot->GetActorLocation() - FVector(0, 0, 50));
			SpawnVehicleFor(PC, Arg, FTransform(Plot->GetActorRotation() + FRotator(0, 90, 0), Front.TransformPosition(FVector(350, 0, 120))), bKeyBox);
		}
		break;
	}
	case ELOPlotAction::KeyIn:
	{
		const FName Vehicle = LOBase::VehicleForPapers(Arg);
		if (!bUse || !Data || Vehicle.IsNone() || !ULOGameSettings::FindVehicle(Vehicle))
		{
			Error = TEXT("Those are not vehicle papers.");
			break;
		}
		if (Data->KeyBox.Num() >= LOBase::KeySlots(Data->GarageLevel))
		{
			Error = Data->GarageLevel > 0 ? TEXT("The key box is full. Upgrade the garage.") : TEXT("Build a garage first.");
			break;
		}
		if (Data->KeyBox.Contains(Vehicle))
		{
			Error = TEXT("Those papers are already filed here.");
			break;
		}
		const FName Papers = Arg;
		if (PS->Commit([Papers](FLOProfile&, FLOInventoryData& Inv) { return Inv.Consume(Papers, 1); }, Error))
		{
			bOk = ChangePlot([Vehicle](FLOPlotData& P) { P.KeyBox.Add(Vehicle); return true; });
			if (!bOk)
			{
				FString Ignored;
				PS->Commit([Papers](FLOProfile&, FLOInventoryData& Inv) { return Inv.TryAdd(FLOItemInstance::Make(Papers, 1, false)); }, Ignored, true);
			}
		}
		break;
	}
	case ELOPlotAction::KeyOut:
	{
		if (!bUse || !Data || !Data->KeyBox.Contains(Arg))
		{
			Error = TEXT("Those papers are not in the key box.");
			break;
		}
		const FName Vehicle = Arg, Papers = LOBase::PapersFor(Arg);
		FLOInventoryData Probe = PS->Inventory;
		if (!Probe.TryAdd(FLOItemInstance::Make(Papers, 1, false)))
		{
			Error = TEXT("You have no room for that.");
			break;
		}
		if (ChangePlot([Vehicle](FLOPlotData& P) { return P.KeyBox.RemoveSingle(Vehicle) == 1; }))
		{
			bOk = PS->Commit([Papers](FLOProfile&, FLOInventoryData& Inv) { return Inv.TryAdd(FLOItemInstance::Make(Papers, 1, false)); }, Error);
		}
		break;
	}
	case ELOPlotAction::Retrieve:
	{
		// Brings your vehicle home from wherever it is. Whatever was in the trunk is left on the ground where it stood.
		ALOVehicle* Mine = nullptr;
		for (TActorIterator<ALOVehicle> It(GetWorld()); It; ++It)
		{
			if (It->OwnerName == PS->GetPlayerName())
			{
				Mine = *It;
			}
		}
		if (!bUse || !Mine)
		{
			Error = TEXT("You have no vehicle out.");
			break;
		}
		if (Mine->Seats.ContainsByPredicate([](const TObjectPtr<ALOCharacter>& C) { return C != nullptr; }))
		{
			Error = TEXT("Someone is in it.");
			break;
		}
		if (!Mine->Trunk.Items.IsEmpty())
		{
			DropItems(MoveTemp(Mine->Trunk.Items), Mine->GetActorLocation() + FVector(0, 0, 80), ALOZoneVolume::GetZoneAt(GetWorld(), Mine->GetActorLocation()));
			Mine->Trunk.Items.Reset();
		}
		UE_LOG(LogLastOut, Log, TEXT("VEHICLE retrieved %s for %s"), *Mine->Kind.ToString(), *PS->GetPlayerName());
		Mine->Destroy();
		PC->ClientNotify(LOCTEXT("Retrieved", "Your vehicle is back in the garage. Its trunk was left where it stood."));
		bOk = true;
		break;
	}
	}

	UE_LOG(LogLastOut, Log, TEXT("PLOT %s %s action=%d arg=%s ok=%d %s"), *PS->GetPlayerName(), *PlotId.ToString(), RawAction, *Arg.ToString(), bOk, *Error);
	if (!bOk && !Error.IsEmpty())
	{
		PC->ClientNotify(FText::FromString(Error));
	}
	Plot->Sync();
	for (TActorIterator<ALOPlayerState> It(GetWorld()); It; ++It)
	{
		if (It->ViewedPlot == Plot && It->HasSession())
		{
			RefreshPlotView(*It);
		}
	}
}

// ---------------------------------------------------------------- Base raids

void ALOGameMode::NotifyPlotCrew(const ALOPlot* Plot, const FText& Message)
{
	const FLOPlotData* Data = GetWorldStore()->FindPlot(Plot->PlotId);
	const FLOSocialData& Groups = GetGameInstance()->GetSubsystem<ULOSocialSubsystem>()->Get();
	for (TActorIterator<ALOPlayerState> It(GetWorld()); It && Data; ++It)
	{
		ALOPlayerController* PC = Cast<ALOPlayerController>(It->GetPlayerController());
		if (PC && It->HasSession() && LOBase::CanUse(*Data, It->GetProfile().PlayerKey, Groups))
		{
			PC->ClientNotify(Message);
		}
	}
}

void ALOGameMode::StartBreach(ALOCharacter* User, ALOPlotStation* Door)
{
	ALOPlayerState* PS = User->GetPlayerState<ALOPlayerState>();
	BeginIncident(PS, LOCTEXT("BaseRaid", "Base raid"), Door->GetActorLocation());
	NotifyPlotCrew(Door->Plot, FText::Format(LOCTEXT("BaseAlarm", "Someone is breaching the base at {0}!"), FText::FromName(Door->Plot->PlotId)));
}

void ALOGameMode::FinishBreach(ALOPlayerController* PC, ALOPlotStation* Door)
{
	ALOPlayerState* PS = PC->GetPlayerState<ALOPlayerState>();
	FString Error;
	ScheduleIncidentEnd(PS);
	const int32 Defence = Door->Plot->GetDefence();
	if (!PS->Commit([Defence](FLOProfile&, FLOInventoryData& Inv) { return LOBase::UseBreaching(Inv, Defence); }, Error))
	{
		return;
	}
	const FLOPlotData* Data = GetWorldStore()->FindPlot(Door->Plot->PlotId);
	const FLOSocialData& Groups = GetGameInstance()->GetSubsystem<ULOSocialSubsystem>()->Get();
	bool bDefended = false;
	for (TActorIterator<ALOPlayerState> It(GetWorld()); It && Data; ++It)
	{
		bDefended |= It->HasSession() && LOBase::CanUse(*Data, It->GetProfile().PlayerKey, Groups);
	}
	// With nobody home, only a little can be taken.
	Door->Plot->StealsLeft = bDefended ? ULOGameSettings::Get().RaidItemsDefended : ULOGameSettings::Get().RaidItemsOffline;
	Door->Plot->BreachedUntil = GetWorld()->GetTimeSeconds() + 300.0;
	Door->Plot->ForceNetUpdate();
	Door->SetOpen(true);
	AddHeat(PS, 1.f);
	NotifyPlotCrew(Door->Plot, LOCTEXT("BaseOpen", "Your base door is down!"));
	UE_LOG(LogLastOut, Log, TEXT("BREACH %s plot=%s defended=%d"), *PS->GetPlayerName(), *Door->Plot->PlotId.ToString(), bDefended);
}

void ALOGameMode::StealFromPlot(ALOPlayerController* PC, ALOPlot* Plot)
{
	ALOPlayerState* PS = PC->GetPlayerState<ALOPlayerState>();
	const FLOPlotData* Data = GetWorldStore()->FindPlot(Plot->PlotId);
	if (!Data || !Plot->IsBreached())
	{
		return;
	}
	if (Plot->StealsLeft <= 0 || Data->Storage.IsEmpty())
	{
		PC->ClientNotify(LOCTEXT("StealDone", "Nothing more you can get at."));
		return;
	}
	TArray<FLOItemInstance> Sorted = Data->Storage;
	Sorted.Sort([](const FLOItemInstance& A, const FLOItemInstance& B) { return ULOGameSettings::GetItemValue(A) > ULOGameSettings::GetItemValue(B); });
	for (const FLOItemInstance& Item : Sorted)
	{
		FLOItemInstance Loot = Item;
		Loot.InstanceId = FGuid::NewGuid();
		Loot.ExtractionId.Invalidate();
		Loot.bContested = true;
		FLOInventoryData Probe = PS->Inventory;
		if (!Probe.TryAdd(Loot))
		{
			continue;
		}
		FString Error;
		if (GetWorldStore()->Change([&](FLOWorldData& World)
		{
			FLOPlotData* Found = World.Plots.FindByPredicate([Plot](const FLOPlotData& P) { return P.PlotId == Plot->PlotId; });
			return Found && Found->Storage.RemoveAll([&Item](const FLOItemInstance& I) { return I.InstanceId == Item.InstanceId; }) == 1;
		}, Error))
		{
			--Plot->StealsLeft;
			PS->Inventory = MoveTemp(Probe); // Contested goods are never saved.
			BeginIncident(PS, LOCTEXT("BaseRaid", "Base raid"), Plot->GetActorLocation());
			PS->ForceNetUpdate();
			UE_LOG(LogLastOut, Log, TEXT("STEAL %s plot=%s item=%s left=%d"), *PS->GetPlayerName(), *Plot->PlotId.ToString(), *Item.ItemId.ToString(), Plot->StealsLeft);
		}
		return;
	}
	PC->ClientNotify(LOCTEXT("StealRoom", "No room for anything in there."));
}

void ALOGameMode::CleanHaul(ALOPlayerController* PC)
{
	ALOPlayerState* PS = PC->GetPlayerState<ALOPlayerState>();
	if (!PS || PS->PlayerRole != ELOPlayerRole::Raider)
	{
		return;
	}
	const FGuid Id = PS->RunId.IsValid() ? PS->RunId : FGuid::NewGuid();
	int32 Secured = 0;
	FString Error;
	if (!PS->Commit([&](FLOProfile& P, FLOInventoryData& Inv)
	{
		// The player stays in this world, so it must not count as an instance they may not come back to.
		const FGuid Before = P.LastExtractionInstance;
		const bool bDone = LOSettlement::Extract(P, Inv, Id, InstanceId, Secured);
		P.LastExtractionInstance = Before;
		return bDone;
	}, Error))
	{
		PC->ClientNotify(FText::FromString(Error));
		return;
	}
	ResolveIncident(PS);
	PS->Heat = 0.f;
	PS->SetRole(ELOPlayerRole::Settler, false);
	UE_LOG(LogLastOut, Log, TEXT("CLEAN %s secured=%d"), *PS->GetPlayerName(), Secured);
	PC->ClientNotify(FText::Format(LOCTEXT("Cleaned", "{0} items are yours now. Nobody is looking for you."), FText::AsNumber(Secured)));
}

// ---------------------------------------------------------------- Territory

void ALOGameMode::UseTerritory(ALOPlayerController* PC, ALOTerritory* Territory)
{
	ALOPlayerState* PS = PC->GetPlayerState<ALOPlayerState>();
	const FDateTime Now = FDateTime::UtcNow();
	const FName Id = Territory->TerritoryId;
	const bool bHeld = Territory->IsHeldBy(PS);
	int64 Income = 0;
	FString Error;
	const bool bOk = GetWorldStore()->Change([&](FLOWorldData& World)
	{
		FLOTerritoryData* Found = World.Territories.FindByPredicate([Id](const FLOTerritoryData& T) { return T.Id == Id; });
		FLOTerritoryData& T = Found ? *Found : World.Territories.AddDefaulted_GetRef();
		if (bHeld)
		{
			Income = LOBase::TerritoryIncome(T, Territory->IncomePerHour, Now);
		}
		else
		{
			T.Id = Id;
			T.ClanId = PS->ClanId;
			T.OwnerKey = PS->GetProfile().PlayerKey;
			T.OwnerName = PS->ClanTag.IsEmpty() ? PS->GetPlayerName() : PS->ClanName;
		}
		T.LastCollect = Now;
		return true;
	}, Error);
	if (!bOk)
	{
		PC->ClientNotify(FText::FromString(Error));
		return;
	}
	if (Income > 0)
	{
		AddMoney(PS, Income, TEXT("Territory"), Error, true);
	}
	Territory->Sync();
	UE_LOG(LogLastOut, Log, TEXT("TERRITORY %s by %s held=%d income=%lld"), *Id.ToString(), *PS->GetPlayerName(), bHeld, Income);
	PC->ClientNotify(bHeld ? FText::Format(LOCTEXT("TerrPaid", "Collected {0} scrip."), FText::AsNumber(Income)) : FText::Format(LOCTEXT("TerrTaken", "{0} is yours. It pays while you hold it."), Territory->DisplayName));
}

// ---------------------------------------------------------------- Vehicles

void ALOGameMode::RequestVehicle(ALOPlayerController* PC, FName Kind, bool bBuy)
{
	ALOPlayerState* PS = PC->GetPlayerState<ALOPlayerState>();
	const FLOVehicleRow* Row = ULOGameSettings::FindVehicle(Kind);
	const ALOCharacter* Character = PC->GetPawn<ALOCharacter>();
	if (!PS || !Row || !Character)
	{
		return;
	}
	const ALOMotorPool* Pool = nullptr;
	for (TActorIterator<ALOMotorPool> It(GetWorld()); It; ++It)
	{
		if (ULOInteractionComponent::IsInRange(Character, *It, 200.f))
		{
			Pool = *It;
		}
	}
	if (bBuy)
	{
		FString Error;
		const bool bOk = Pool && Row->Price > 0 && PS->Commit([&](FLOProfile& P, FLOInventoryData& Inv)
		{
			if (!Row->Unlock.IsNone() && !P.Unlocks.Contains(Row->Unlock))
			{
				Error = TEXT("Unlock that vehicle in the tree first.");
				return false;
			}
			if (P.Vehicles.Contains(Kind) || P.Currency < Row->Price)
			{
				Error = P.Vehicles.Contains(Kind) ? TEXT("You own that one.") : TEXT("Not enough scrip.");
				return false;
			}
			P.Currency -= Row->Price;
			P.Vehicles.Add(Kind);
			// The papers: file them in a garage key box to keep the vehicle at home and share it with the crew.
			Inv.TryAdd(FLOItemInstance::Make(LOBase::PapersFor(Kind), 1, false));
			AddRecord(P, TEXT("Vehicle"), -Row->Price);
			return true;
		}, Error);
		PC->ClientNotify(bOk ? FText::Format(LOCTEXT("VehicleBought", "{0} is yours."), Row->DisplayName) : FText::FromString(Error));
		return;
	}
	if (Pool)
	{
		SpawnVehicleFor(PC, Kind, FTransform(Pool->GetActorRotation() - FRotator(0, 90, 0), Pool->GetActorTransform().TransformPositionNoScale(FVector(520, 0, 90))));
	}
	else if (PS->ViewedPlot)
	{
		PlotAction(PC, uint8(ELOPlotAction::TakeVehicle), Kind, FGuid(), FString());
	}
}

void ALOGameMode::SpawnVehicleFor(ALOPlayerController* PC, FName Kind, const FTransform& At, bool bKeyBox)
{
	ALOPlayerState* PS = PC->GetPlayerState<ALOPlayerState>();
	const FLOVehicleRow* Row = ULOGameSettings::FindVehicle(Kind);
	if (!Row || PS->bIncidentActive || (Row->Price > 0 && !bKeyBox && !PS->GetProfile().Vehicles.Contains(Kind)))
	{
		PC->ClientNotify(LOCTEXT("VehicleNot", "You do not own that one."));
		return;
	}
	// One each. The old one goes back, unless it is being used or still has goods in it.
	for (TActorIterator<ALOVehicle> It(GetWorld()); It; ++It)
	{
		if (It->OwnerName == PS->GetPlayerName())
		{
			if (!It->Trunk.Items.IsEmpty() || It->Seats.ContainsByPredicate([](const TObjectPtr<ALOCharacter>& C) { return C != nullptr; }))
			{
				PC->ClientNotify(LOCTEXT("VehicleBusy", "Your other vehicle is in use or still loaded. Retrieve it at your garage."));
				return;
			}
			It->Destroy();
		}
	}
	if (GetWorld()->OverlapBlockingTestByProfile(At.GetLocation() + FVector(0, 0, 40), At.GetRotation(), TEXT("BlockAllDynamic"), FCollisionShape::MakeBox(FVector(200, 90, 40))))
	{
		PC->ClientNotify(LOCTEXT("VehicleSpace", "Something is in the way out front."));
		return;
	}
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	if (ALOVehicle* Vehicle = GetWorld()->SpawnActor<ALOVehicle>(ALOVehicle::StaticClass(), At, Params))
	{
		Vehicle->Setup(Kind, PS);
		PC->ClientOpenPage(uint8(ELOMenuPage::None));
		UE_LOG(LogLastOut, Log, TEXT("VEHICLE %s for %s"), *Kind.ToString(), *PS->GetPlayerName());
	}
}

void ALOGameMode::MoveTrunkItem(ALOPlayerController* PC, ALOVehicle* Vehicle, const FGuid& ItemId, bool bStore)
{
	ALOPlayerState* PS = PC->GetPlayerState<ALOPlayerState>();
	const ALOCharacter* Character = PC->GetPawn<ALOCharacter>();
	if (!PS || !Character || Character->IsDead() || PS->PlayerRole == ELOPlayerRole::Settler || !ULOInteractionComponent::IsInRange(Character, Vehicle, 150.f))
	{
		return;
	}
	// Unsecured goods live only in memory, so this needs no save.
	FLOInventoryData& From = bStore ? PS->Inventory : Vehicle->Trunk;
	FLOInventoryData& To = bStore ? Vehicle->Trunk : PS->Inventory;
	const FLOItemInstance* Item = From.Find(ItemId);
	if (!Item || !Item->bContested)
	{
		PC->ClientNotify(LOCTEXT("TrunkHot", "The trunk is for hot goods only."));
		return;
	}
	if (bStore)
	{
		const FLOVehicleRow* Ride = ULOGameSettings::FindVehicle(Vehicle->Kind);
		const int32 Limit = Ride ? Ride->CargoCases : 2;
		if (!LOSettlement::CargoFits(Vehicle->Trunk, *Item, Limit))
		{
			PC->ClientNotify(FText::Format(LOCTEXT("TrunkCases", "The {0} takes {1} cargo {1}|plural(one=case,other=cases)."), Ride ? Ride->DisplayName : FText::FromName(Vehicle->Kind), Limit));
			return;
		}
	}
	if (!To.TryAdd(*Item))
	{
		PC->ClientNotify(LOCTEXT("TrunkFull", "No room."));
		return;
	}
	From.Items.RemoveAll([&ItemId](const FLOItemInstance& I) { return I.InstanceId == ItemId; });
	PS->ForceNetUpdate();
	Vehicle->ForceNetUpdate();
}

#undef LOCTEXT_NAMESPACE
