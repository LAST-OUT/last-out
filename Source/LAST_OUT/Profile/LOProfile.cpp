#include "Profile/LOProfile.h"

#include "HAL/FileManager.h"
#include "HAL/IConsoleManager.h"
#include "JsonObjectConverter.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Net/LOStateClient.h"

#if !UE_BUILD_SHIPPING
static TAutoConsoleVariable<int32> CVarFailSaves(TEXT("LO.FailSaves"), 0, TEXT("Test only: make every profile save fail."));
#endif

/** TEST STORE: one JSON file per player under Saved/LastOut/Profiles, shared by all local server processes. */
class FLOFileProfileStore : public ILOProfileStore
{
public:
	static FString PathFor(const FString& Key)
	{
		return FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("LastOut"), TEXT("Profiles"), Key + TEXT(".json"));
	}

	virtual bool Load(const FString& Key, FLOProfile& Out, FString& OutError) override
	{
		Out = FLOProfile();
		Out.PlayerKey = Key;
		const FString Path = PathFor(Key);
		if (!IFileManager::Get().FileExists(*Path))
		{
			return true;
		}
		FString Text;
		if (!FFileHelper::LoadFileToString(Text, *Path) || !FJsonObjectConverter::JsonObjectStringToUStruct(Text, &Out))
		{
			// Never fall back to an empty profile here: that would wipe the player on the next save.
			OutError = TEXT("Your profile could not be read. Try again.");
			UE_LOG(LogLastOut, Error, TEXT("Unreadable profile: %s"), *Path);
			return false;
		}
		return true;
	}

	virtual bool Save(const FLOProfile& Profile, FString& OutError) override
	{
#if !UE_BUILD_SHIPPING
		if (CVarFailSaves.GetValueOnGameThread() != 0)
		{
			OutError = TEXT("Storage unavailable (test).");
			return false;
		}
#endif
		FString Text;
		const FString Path = PathFor(Profile.PlayerKey);
		const FString Temp = Path + TEXT(".") + FGuid::NewGuid().ToString() + TEXT(".tmp");
		// Write beside, then replace, so a crash can never leave half a profile.
		if (!FJsonObjectConverter::UStructToJsonObjectString(Profile, Text) ||
			!FFileHelper::SaveStringToFile(Text, *Temp, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM) ||
			!IFileManager::Get().Move(*Path, *Temp, true, true))
		{
			IFileManager::Get().Delete(*Temp, false, true, true);
			OutError = TEXT("Storage unavailable.");
			return false;
		}
		return true;
	}
};

/**
 * Profiles kept by the State service (-LOState=). Each Save is a compare-and-swap against the revision this process
 * last loaded, so two instances can never both write the same player.
 */
class FLOStateProfileStore : public ILOProfileStore
{
public:
	virtual bool Load(const FString& Key, FLOProfile& Out, FString& OutError) override
	{
		Out = FLOProfile();
		Out.PlayerKey = Key;
		FString Text;
		int64 Rev = 0;
		if (!LOState::GetDoc(TEXT("profile/") + Key, Text, Rev, OutError))
		{
			return false;
		}
		Seen.Add(Key, Rev);
		if (Rev == 0 || Text.IsEmpty())
		{
			return true;
		}
		if (!FJsonObjectConverter::JsonObjectStringToUStruct(Text, &Out))
		{
			OutError = TEXT("Your profile could not be read. Try again.");
			UE_LOG(LogLastOut, Error, TEXT("Unreadable profile from the State: %s"), *Key);
			return false;
		}
		Out.PlayerKey = Key;
		return true;
	}

	virtual bool Save(const FLOProfile& Profile, FString& OutError) override
	{
#if !UE_BUILD_SHIPPING
		if (CVarFailSaves.GetValueOnGameThread() != 0)
		{
			OutError = TEXT("Storage unavailable (test).");
			return false;
		}
#endif
		FString Text;
		const int64* Rev = Seen.Find(Profile.PlayerKey);
		int64 NewRev = 0;
		bool bConflict = false;
		if (!Rev || !FJsonObjectConverter::UStructToJsonObjectString(Profile, Text) || !LOState::PutDoc(TEXT("profile/") + Profile.PlayerKey, Text, *Rev, NewRev, bConflict, OutError))
		{
			OutError = bConflict ? TEXT("This session no longer owns the profile.") : OutError.IsEmpty() ? TEXT("Storage unavailable.") : OutError;
			return false;
		}
		Seen.Add(Profile.PlayerKey, NewRev);
		return true;
	}

private:
	/** Last revision seen per player; Save only succeeds on top of it. */
	TMap<FString, int64> Seen;
};

const FLOTransaction* FLOProfile::FindTransaction(const FGuid& Id) const
{
	return Ledger.FindByPredicate([&Id](const FLOTransaction& T) { return T.Id == Id; });
}

bool LOSettlement::Extract(FLOProfile& Profile, FLOInventoryData& Inventory, const FGuid& ExtractionId, const FGuid& InstanceId, int32& OutSecured)
{
	OutSecured = 0;
	if (!ExtractionId.IsValid())
	{
		return false;
	}
	if (const FLOTransaction* Done = Profile.FindTransaction(ExtractionId))
	{
		OutSecured = Done->ItemCount;
		return Done->Kind == TEXT("Extract");
	}

	const TSet<FGuid> AlreadySettled(Profile.SettledItems);
	auto Secure = [&](FLOItemInstance& Item)
	{
		Item.bContested = false;
		Item.ExtractionId = ExtractionId;
		Profile.SettledItems.Add(Item.InstanceId);
		++OutSecured;
	};

	for (int32 Index = Inventory.Items.Num() - 1; Index >= 0; --Index)
	{
		FLOItemInstance& Item = Inventory.Items[Index];
		if (Item.bFactionIssue || (Item.bContested && AlreadySettled.Contains(Item.InstanceId)))
		{
			// Issue gear stays behind. A contested id this profile already settled can only be a duplicate,
			// because secured items get a new id when they are dropped (see ALOGameMode::DropItems).
			Inventory.Items.RemoveAt(Index);
		}
		else if (Item.bContested)
		{
			Secure(Item);
		}
	}
	if (Inventory.Backpack.IsValid() && Inventory.Backpack.bContested)
	{
		Secure(Inventory.Backpack);
	}

	FLOTransaction& Record = Profile.Ledger.AddDefaulted_GetRef();
	Record.Id = ExtractionId;
	Record.Kind = TEXT("Extract");
	Record.ItemCount = OutSecured;
	Profile.CompletedExtractions++;
	Profile.LastExtractionInstance = InstanceId;
	return true;
}

bool LOSettlement::Sell(FLOProfile& Profile, FLOInventoryData& Inventory, const FGuid& SaleId, const TArray<FGuid>& ItemIds, float Rate, int64& OutPayout, FString& OutError, bool bCredit, bool* bOutRepeat)
{
	OutPayout = 0;
	if (!SaleId.IsValid())
	{
		OutError = TEXT("Invalid sale.");
		return false;
	}
	if (const FLOTransaction* Done = Profile.FindTransaction(SaleId))
	{
		if (bOutRepeat) { *bOutRepeat = true; }
		if (Done->Kind != TEXT("Sell"))
		{
			OutError = TEXT("Invalid sale.");
			return false;
		}
		OutPayout = Done->Amount;
		return true;
	}

	const TSet<FGuid> Unique(ItemIds);
	if (Unique.IsEmpty())
	{
		OutError = TEXT("Nothing selected.");
		return false;
	}
	double Total = 0.0;
	for (const FGuid& Id : Unique)
	{
		const FLOItemInstance* Item = Inventory.Find(Id);
		const FLOTransaction* Source = Item ? Profile.FindTransaction(Item->ExtractionId) : nullptr;
		if (!Item || Item->bContested || Item->bFactionIssue || !Source || (Source->Kind != TEXT("Extract") && Source->Kind != TEXT("Salary") && Source->Kind != TEXT("Stash")))
		{
			OutError = TEXT("Only secured goods from a completed extraction can be sold.");
			return false;
		}
		const int32 Value = ULOGameSettings::GetItemValue(*Item);
		if (Value <= 0)
		{
			OutError = TEXT("The market will not buy one of these items.");
			return false;
		}
		Total += Value;
	}

	OutPayout = FMath::FloorToInt64(Total * FMath::Max(0.f, Rate));
	Inventory.Items.RemoveAll([&Unique](const FLOItemInstance& I) { return Unique.Contains(I.InstanceId); });
	if (bCredit) { Profile.Currency += OutPayout; }
	FLOTransaction& Record = Profile.Ledger.AddDefaulted_GetRef();
	Record.Id = SaleId;
	Record.Kind = TEXT("Sell");
	Record.Amount = OutPayout;
	Record.ItemCount = Unique.Num();
	return true;
}

int32 LOSettlement::CollectDeliveries(FLOProfile& Profile, FLOInventoryData& Inventory)
{
	int32 Moved = 0;
	for (int32 Index = Profile.Deliveries.Num() - 1; Index >= 0; --Index)
	{
		if (Inventory.TryAdd(Profile.Deliveries[Index]))
		{
			Profile.Deliveries.RemoveAt(Index);
			++Moved;
		}
	}
	return Moved;
}

bool LOSettlement::Fence(FLOProfile& Profile, FLOInventoryData& Inventory, const FGuid& SaleId, float Rate, FIntPoint BaseSize, int64& OutPayout, FString& OutError, bool bCredit, bool* bOutRepeat)
{
	OutPayout = 0;
	if (const FLOTransaction* Done = Profile.FindTransaction(SaleId))
	{
		if (bOutRepeat) { *bOutRepeat = true; }
		OutPayout = Done->Amount;
		return Done->Kind == TEXT("Fence");
	}
	// What is in your hands or on your back is not for sale.
	auto IsGoods = [](const FLOItemInstance& I) { return I.bContested && !I.bEquipped; };
	TArray<FLOItemInstance> Goods = Inventory.Items.FilterByPredicate(IsGoods);
	if (!SaleId.IsValid() || Goods.IsEmpty())
	{
		OutError = TEXT("The fence only wants hot goods.");
		return false;
	}
	double Total = 0.0;
	for (const FLOItemInstance& Item : Goods)
	{
		Total += ULOGameSettings::GetItemValue(Item);
	}
	Inventory.Items.RemoveAll(IsGoods);
	OutPayout = FMath::FloorToInt64(Total * FMath::Clamp(Rate, 0.f, 1.f));
	if (bCredit) { Profile.Currency += OutPayout; }
	FLOTransaction& Record = Profile.Ledger.AddDefaulted_GetRef();
	Record.Id = SaleId;
	Record.Kind = TEXT("Fence");
	Record.Amount = OutPayout;
	Record.ItemCount = Goods.Num();
	return true;
}

bool LOSettlement::IsCargo(FName ItemId)
{
	// The item row's bCargo flag (Tools/lo_loot.py); the first three cases also count while an older data table lacks it.
	const FLOItemRow* Row = ULOGameSettings::FindItem(ItemId);
	return (Row && Row->bCargo) || ItemId == TEXT("MedicalCargo") || ItemId == TEXT("WeaponCase") || ItemId == TEXT("ArmouryCrate");
}

bool LOSettlement::CargoFits(const FLOInventoryData& Trunk, const FLOItemInstance& Item, int32 Limit)
{
	if (!IsCargo(Item.ItemId))
	{
		return true;
	}
	int32 Cases = 0;
	for (const FLOItemInstance& Carried : Trunk.Items)
	{
		Cases += IsCargo(Carried.ItemId) ? Carried.Quantity : 0;
	}
	return Cases + Item.Quantity <= Limit;
}

bool LOSettlement::Smuggle(FLOProfile& Profile, FLOInventoryData& Inventory, const FGuid& SaleId, float Rate, int64& OutPayout, FString& OutError, bool* bOutRepeat)
{
	OutPayout = 0;
	if (const FLOTransaction* Done = Profile.FindTransaction(SaleId))
	{
		if (bOutRepeat) { *bOutRepeat = true; }
		OutPayout = Done->Amount;
		return Done->Kind == TEXT("Smuggle");
	}
	auto IsGoods = [](const FLOItemInstance& I) { return IsCargo(I.ItemId) && !I.bEquipped && !I.bFactionIssue; };
	const TArray<FLOItemInstance> Goods = Inventory.Items.FilterByPredicate(IsGoods);
	if (!SaleId.IsValid() || Goods.IsEmpty())
	{
		OutError = TEXT("The van only takes cargo cases.");
		return false;
	}
	double Total = 0.0;
	for (const FLOItemInstance& Item : Goods)
	{
		Total += ULOGameSettings::GetItemValue(Item);
	}
	Inventory.Items.RemoveAll(IsGoods);
	OutPayout = FMath::FloorToInt64(Total * FMath::Clamp(Rate, 0.f, 2.f));
	FLOTransaction& Record = Profile.Ledger.AddDefaulted_GetRef();
	Record.Id = SaleId;
	Record.Kind = TEXT("Smuggle");
	Record.Amount = OutPayout;
	Record.ItemCount = Goods.Num();
	return true;
}

bool LOSettlement::MoveLockerItem(FLOProfile& Profile, FLOInventoryData& Inventory, const FGuid& ItemId, bool bStore, FIntPoint LockerSize, FString& OutError)
{
	FLOInventoryData Locker;
	Locker.Items = Profile.Locker;
	Locker.Size = LockerSize;
	FLOInventoryData Carried = Inventory;
	FLOInventoryData& From = bStore ? Carried : Locker;
	FLOInventoryData& To = bStore ? Locker : Carried;

	const FLOItemInstance* Found = From.Find(ItemId);
	if (!Found)
	{
		OutError = TEXT("That item is not there.");
		return false;
	}
	if (Found->bContested || Found->bFactionIssue)
	{
		OutError = TEXT("Only secured goods can be stored.");
		return false;
	}
	const FLOItemInstance Item = *Found;
	From.Items.RemoveAll([&ItemId](const FLOItemInstance& I) { return I.InstanceId == ItemId; });
	if (!To.TryAdd(Item))
	{
		OutError = bStore ? TEXT("Your locker is full.") : TEXT("You have no room for that.");
		return false;
	}
	Profile.Locker = MoveTemp(Locker.Items);
	Inventory = MoveTemp(Carried);
	return true;
}

bool LOSettlement::ClaimStarterKit(FLOProfile& Profile, FLOInventoryData& Inventory, const TArray<FLOLootEntry>& Kit, FString& OutError)
{
	if (Profile.bStarterKitClaimed)
	{
		OutError = TEXT("You already had your kit.");
		return false;
	}
	FLOInventoryData Next = Inventory;
	for (const FLOLootEntry& Entry : Kit)
	{
		FLOItemInstance Item = FLOItemInstance::Make(Entry.ItemId, Entry.MinQuantity, false);
		Item.bStarter = true;
		if (!Next.TryAdd(Item))
		{
			OutError = TEXT("Make some room first.");
			return false;
		}
	}
	Inventory = MoveTemp(Next);
	Profile.bStarterKitClaimed = true;
	return true;
}

void LOSettlement::StowPersonal(FLOProfile& Profile, FLOInventoryData& Inventory, FIntPoint BaseSize)
{
	Profile.StowedItems.Append(Inventory.Items);
	if (Inventory.Backpack.IsValid())
	{
		Profile.StowedBackpack = Inventory.Backpack;
	}
	Inventory.Items.Reset();
	Inventory.Backpack = FLOItemInstance();
	Inventory.RefreshSize(BaseSize);
}

void LOSettlement::RestorePersonal(FLOProfile& Profile, FLOInventoryData& Inventory, FIntPoint BaseSize)
{
	if (Profile.StowedBackpack.IsValid() && !Inventory.Backpack.IsValid())
	{
		Inventory.Backpack = Profile.StowedBackpack;
		Profile.StowedBackpack = FLOItemInstance();
		Inventory.RefreshSize(BaseSize);
	}
	for (const FLOItemInstance& Item : Profile.StowedItems)
	{
		// Keep the old layout where it still fits, and never lose an item to a full grid.
		if (Item.bEquipped || Inventory.CanPlace(Item, Item.Pos, Item.bRotated) || !Inventory.TryAdd(Item))
		{
			Inventory.Items.Add(Item);
		}
	}
	Profile.StowedItems.Reset();
}

void LOSettlement::HandInEvidence(FLOProfile& Profile, FLOInventoryData& Inventory, float Rate, int32 Officers, float LootChance, FIntPoint BaseSize, int64& OutShare)
{
	OutShare = 0;
	TArray<FLOItemInstance> Evidence = Inventory.Items.FilterByPredicate([](const FLOItemInstance& I) { return I.bContested; });
	Inventory.Items.RemoveAll([](const FLOItemInstance& I) { return I.bContested; });
	if (Inventory.Backpack.IsValid() && Inventory.Backpack.bContested)
	{
		Evidence.Add(Inventory.Backpack);
		Inventory.Backpack = FLOItemInstance();
		Inventory.RefreshSize(BaseSize);
	}
	LogEvidence(Profile, MoveTemp(Evidence), Rate, Officers, LootChance, OutShare);
}

void LOSettlement::AddTicket(FLOProfile& Profile, int32 Rank)
{
	if (Rank > 0 && Rank < 16)
	{
		Profile.RankTickets.SetNumZeroed(FMath::Max(Profile.RankTickets.Num(), Rank + 1));
		++Profile.RankTickets[Rank];
	}
}

int32 LOSettlement::UseTicket(FLOProfile& Profile, int32 WantedRank)
{
	if (WantedRank <= 0 || Profile.GetTickets(WantedRank) <= 0)
	{
		return 0;
	}
	--Profile.RankTickets[WantedRank];
	return WantedRank;
}

void LOSettlement::LogEvidence(FLOProfile& Profile, TArray<FLOItemInstance> Evidence, float Rate, int32 Officers, float LootChance, int64& OutShare)
{
	OutShare = 0;
	if (Evidence.IsEmpty())
	{
		return;
	}
	double Value = 0.0;
	for (FLOItemInstance& Item : Evidence)
	{
		if (FMath::FRand() < LootChance)
		{
			Item.InstanceId = FGuid::NewGuid();
			Item.ExtractionId.Invalidate();
			Item.bContested = false;
			Profile.PendingSalaryItems.Add(Item);
		}
		else
		{
			Value += ULOGameSettings::GetItemValue(Item);
		}
	}
	const int64 Pool = FMath::FloorToInt64(Value * FMath::Max(0.f, Rate));
	OutShare = Pool / FMath::Max(1, Officers);
	const int64 Mine = Pool - OutShare * (FMath::Max(1, Officers) - 1);
	Profile.PendingSalary += Mine;
	FLOTransaction& Record = Profile.Ledger.AddDefaulted_GetRef();
	Record.Id = FGuid::NewGuid();
	Record.Kind = TEXT("Evidence");
	Record.Amount = Mine;
	Record.ItemCount = Evidence.Num();
}

void LOSettlement::CollectSalary(FLOProfile& Profile, FLOInventoryData& Inventory, int64& OutMoney, int32& OutItems)
{
	OutMoney = Profile.PendingSalary;
	OutItems = 0;
	const FGuid Id = FGuid::NewGuid();
	for (int32 Index = Profile.PendingSalaryItems.Num() - 1; Index >= 0; --Index)
	{
		FLOItemInstance Item = Profile.PendingSalaryItems[Index];
		Item.ExtractionId = Id; // Salary goods are lawful, so the market accepts them.
		if (Inventory.TryAdd(Item))
		{
			Profile.PendingSalaryItems.RemoveAt(Index);
			++OutItems;
		}
	}
	if (OutMoney > 0 || OutItems > 0)
	{
		Profile.Currency += OutMoney;
		Profile.PendingSalary = 0;
		FLOTransaction& Record = Profile.Ledger.AddDefaulted_GetRef();
		Record.Id = Id;
		Record.Kind = TEXT("Salary");
		Record.Amount = OutMoney;
		Record.ItemCount = OutItems;
	}
}

bool LOSettlement::CanResearch(FName Id, const TArray<FName>& Unlocks, int64 Currency, int32 HomeTier, int32 Extractions, FString& OutError)
{
	const FLOUnlockRow* Row = ULOGameSettings::FindUnlock(Id);
	if (!Row || Unlocks.Contains(Id))
	{
		OutError = Row ? TEXT("Already unlocked.") : TEXT("Unknown unlock.");
		return false;
	}
	for (const FName& Need : Row->Requires)
	{
		if (!Unlocks.Contains(Need))
		{
			const FLOUnlockRow* Other = ULOGameSettings::FindUnlock(Need);
			OutError = FString::Printf(TEXT("Unlock %s first."), Other ? *Other->DisplayName.ToString() : *Need.ToString());
			return false;
		}
	}
	if (HomeTier < Row->District)
	{
		OutError = FString::Printf(TEXT("Needs a home in a tier %d district."), Row->District);
		return false;
	}
	if (Extractions < Row->Extractions)
	{
		OutError = FString::Printf(TEXT("Needs %d extractions (you have %d)."), Row->Extractions, Extractions);
		return false;
	}
	if (Currency < Row->Cost)
	{
		OutError = FString::Printf(TEXT("Costs %d scrip."), Row->Cost);
		return false;
	}
	return true;
}

bool LOSettlement::Research(FLOProfile& Profile, FName Id, FString& OutError)
{
	if (!CanResearch(Id, Profile.Unlocks, Profile.Currency, Profile.HomeTier, Profile.CompletedExtractions, OutError))
	{
		return false;
	}
	const int32 Cost = FMath::Max(0, ULOGameSettings::FindUnlock(Id)->Cost);
	Profile.Currency -= Cost;
	Profile.Unlocks.Add(Id);
	FLOTransaction& Record = Profile.Ledger.AddDefaulted_GetRef();
	Record.Id = FGuid::NewGuid();
	Record.Kind = TEXT("Unlock");
	Record.Amount = -Cost;
	return true;
}

int32 LOSettlement::GetGearPrice(const FLOUnlockRow& Row, bool bCity, float Rate)
{
	return FMath::Max(0, FMath::CeilToInt32(Row.Price * (bCity ? FMath::Max(1.f, ULOGameSettings::Get().CityShopRate) : 1.f) * FMath::Clamp(Rate, 0.f, 1.f)));
}

bool LOSettlement::BuyGear(FLOProfile& Profile, FLOInventoryData& Inventory, const FGuid& PurchaseId, FName UnlockId, bool bCity, FString& OutError, float Rate)
{
	if (const FLOTransaction* Done = Profile.FindTransaction(PurchaseId))
	{
		return Done->Kind == TEXT("Gear");
	}
	const FLOUnlockRow* Row = ULOGameSettings::FindUnlock(UnlockId);
	const FLOItemRow* Item = Row ? ULOGameSettings::FindItem(Row->ItemId) : nullptr;
	if (!PurchaseId.IsValid() || !Item || Row->Price <= 0)
	{
		OutError = TEXT("Not for sale.");
		return false;
	}
	if (bCity ? Item->Tier > ULOGameSettings::Get().CityShopTier : !Profile.Unlocks.Contains(UnlockId))
	{
		OutError = bCity ? TEXT("This shop does not have that.") : TEXT("Unlock it in the tree first.");
		return false;
	}
	const int32 Price = GetGearPrice(*Row, bCity, Rate);
	if (Profile.Currency < Price)
	{
		OutError = TEXT("Not enough scrip.");
		return false;
	}
	const FLOItemInstance Copy = FLOItemInstance::Make(Row->ItemId, Row->Quantity, false);
	if (!Inventory.TryAdd(Copy))
	{
		OutError = TEXT("You have no room for that.");
		return false;
	}
	Profile.Currency -= Price;
	FLOTransaction& Record = Profile.Ledger.AddDefaulted_GetRef();
	Record.Id = PurchaseId;
	Record.Kind = TEXT("Gear");
	Record.Amount = -Price;
	Record.ItemCount = 1;
	return true;
}

void LOSettlement::SyncItems(FLOProfile& Profile, const FLOInventoryData& Inventory)
{
	auto Persists = [](const FLOItemInstance& I) { return I.IsValid() && !I.bContested && !I.bFactionIssue; };
	Profile.Items = Inventory.Items.FilterByPredicate(Persists);
	Profile.Backpack = Persists(Inventory.Backpack) ? Inventory.Backpack : FLOItemInstance();
}

void ULOProfileSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	if (LOState::IsRemote())
	{
		Store = MakeUnique<FLOStateProfileStore>();
	}
	else
	{
		Store = MakeUnique<FLOFileProfileStore>();
	}
}

void ULOProfileSubsystem::Deinitialize()
{
	OnShutdown.Broadcast();
	Store.Reset();
	Super::Deinitialize();
}

bool ULOProfileSubsystem::IsValidKey(const FString& Key)
{
	// Keys become file names in the test store, so keep them strictly alphanumeric.
	if (Key.IsEmpty() || Key.Len() > 64)
	{
		return false;
	}
	for (const TCHAR C : Key)
	{
		const bool bOk = (C >= 'a' && C <= 'z') || (C >= 'A' && C <= 'Z') || (C >= '0' && C <= '9') || C == '_' || C == '-';
		if (!bOk)
		{
			return false;
		}
	}
	return true;
}

static bool IsLeasedElsewhere(const FLOProfile& Profile, const FGuid& InstanceId)
{
	return Profile.SessionInstance.IsValid() && Profile.SessionInstance != InstanceId && Profile.SessionExpiry > FDateTime::UtcNow();
}

bool ULOProfileSubsystem::CanOpenSession(const FString& Key, const FGuid& InstanceId, FString& OutError)
{
	FLOProfile Profile;
	if (!IsValidKey(Key))
	{
		OutError = TEXT("Invalid player key.");
		return false;
	}
	if (!Store->Load(Key, Profile, OutError))
	{
		return false;
	}
	if (IsLeasedElsewhere(Profile, InstanceId))
	{
		OutError = TEXT("Your previous session is still closing. Try again shortly.");
		return false;
	}
	if (Profile.LastExtractionInstance == InstanceId)
	{
		OutError = TEXT("You already extracted from this instance. Queue for a fresh one.");
		return false;
	}
	return true;
}

bool ULOProfileSubsystem::OpenSession(const FString& Key, const FGuid& InstanceId, FLOProfile& Out, FString& OutError)
{
	if (!CanOpenSession(Key, InstanceId, OutError) || !Store->Load(Key, Out, OutError))
	{
		return false;
	}
	Out.SessionInstance = InstanceId;
	Out.SessionExpiry = FDateTime::UtcNow() + FTimespan::FromSeconds(LeaseSeconds);
	Out.Revision++;
	return Store->Save(Out, OutError);
}

bool ULOProfileSubsystem::Commit(FLOProfile& Profile, const FGuid& InstanceId, FString& OutError)
{
	FLOProfile Current;
	if (!Store->Load(Profile.PlayerKey, Current, OutError))
	{
		return false;
	}
	if (Current.SessionInstance != InstanceId || Current.Revision != Profile.Revision)
	{
		OutError = TEXT("This session no longer owns the profile.");
		UE_LOG(LogLastOut, Error, TEXT("Commit refused for %s: lease or revision mismatch"), *Profile.PlayerKey);
		return false;
	}
	FLOProfile Next = Profile;
	Next.Revision++;
	Next.SessionExpiry = FDateTime::UtcNow() + FTimespan::FromSeconds(LeaseSeconds);
	if (!Store->Save(Next, OutError))
	{
		return false;
	}
	Profile = MoveTemp(Next);
	return true;
}

bool ULOProfileSubsystem::CloseSession(FLOProfile& Profile, const FGuid& InstanceId)
{
	FString Error;
	FLOProfile Current;
	if (!Store->Load(Profile.PlayerKey, Current, Error) || Current.SessionInstance != InstanceId || Current.Revision != Profile.Revision)
	{
		return false;
	}
	FLOProfile Next = Profile;
	Next.Revision++;
	Next.SessionInstance.Invalidate();
	Next.SessionExpiry = FDateTime(0);
	if (!Store->Save(Next, Error))
	{
		return false;
	}
	Profile = MoveTemp(Next);
	return true;
}

// ---------------------------------------------------------------- Laundering, bank, ATMs

int64 LOMoney::RatePerHour(int32 MachineLevel)
{
	static const float Boost[] = { 0.f, 0.35f, 1.f, 3.f };
	return int64(100000.0 * (1.0 + Boost[FMath::Clamp(MachineLevel, 0, 3)]));
}

void LOMoney::Advance(FLOProfile& Profile, const FDateTime& Now)
{
	if (Profile.WashDirty <= 0 || Profile.WashUpdated.GetTicks() == 0)
	{
		Profile.WashUpdated = Now;
		return;
	}
	const double Seconds = FMath::Max(0.0, (Now - Profile.WashUpdated).GetTotalSeconds());
	const int64 Done = FMath::Min(Profile.WashDirty, int64(Seconds * double(RatePerHour(Profile.WashLevel)) / 3600.0));
	if (Done <= 0)
	{
		return; // Keep the old time so small steps still add up.
	}
	Profile.WashDirty -= Done;
	Profile.WashClean += Done;
	// Move the clock only by the time that money took, so nothing is lost to rounding.
	Profile.WashUpdated = Profile.WashDirty > 0 ? Profile.WashUpdated + FTimespan::FromSeconds(double(Done) * 3600.0 / double(RatePerHour(Profile.WashLevel))) : Now;
}

int64 LOMoney::SecondsLeft(const FLOProfile& Profile)
{
	return Profile.WashDirty <= 0 ? 0 : FMath::CeilToInt64(double(Profile.WashDirty) * 3600.0 / double(RatePerHour(Profile.WashLevel)));
}

bool LOMoney::Load(FLOProfile& Profile, int64 Amount, int32 MachineLevel, const FDateTime& Now, FString& OutError)
{
	const int64 Moving = Amount <= 0 ? Profile.Currency : Amount;
	if (Moving <= 0 || Moving > Profile.Currency)
	{
		OutError = TEXT("Not enough cash on you.");
		return false;
	}
	Advance(Profile, Now);
	Profile.WashLevel = FMath::Clamp(MachineLevel, 0, 3);
	if (Profile.WashDirty <= 0)
	{
		Profile.WashUpdated = Now;
	}
	Profile.Currency -= Moving;
	Profile.WashDirty += Moving;
	return true;
}

bool LOMoney::Transfer(FLOProfile& Profile, const FDateTime& Now, int64& OutMoved, FString& OutError)
{
	OutMoved = 0;
	if (!Profile.bBankAccount)
	{
		OutError = TEXT("Open a bank account first (the bank counter in Ashford Reach).");
		return false;
	}
	Advance(Profile, Now);
	if (Profile.WashClean <= 0)
	{
		OutError = TEXT("Nothing clean yet.");
		return false;
	}
	OutMoved = Profile.WashClean;
	Profile.Bank += OutMoved;
	Profile.WashClean = 0;
	return true;
}

bool LOMoney::OpenAccount(FLOProfile& Profile, bool bWanted, FString& OutError)
{
	if (Profile.bBankAccount)
	{
		OutError = TEXT("You already have an account.");
		return false;
	}
	if (bWanted)
	{
		OutError = TEXT("The bank does not serve criminals. Lose the mask and the heat first.");
		return false;
	}
	if (Profile.Currency < AccountPrice)
	{
		OutError = FString::Printf(TEXT("Opening an account costs $%lld."), AccountPrice);
		return false;
	}
	Profile.Currency -= AccountPrice;
	Profile.bBankAccount = true;
	return true;
}

bool LOMoney::Withdraw(FLOProfile& Profile, int64 Amount, int64& OutTaken, FString& OutError)
{
	OutTaken = 0;
	if (!Profile.bBankAccount)
	{
		OutError = TEXT("No bank account.");
		return false;
	}
	const int64 Taking = Amount <= 0 ? Profile.Bank : Amount;
	if (Taking <= 0 || Taking > Profile.Bank)
	{
		OutError = TEXT("Not enough in the bank.");
		return false;
	}
	Profile.Bank -= Taking;
	Profile.Currency += Taking;
	OutTaken = Taking;
	return true;
}

int64 LOStash::NextRowPrice(int32 InRows)
{
	static const int64 Prices[] = { 60000, 180000, 450000 };
	const int32 Clamped = FMath::Clamp(InRows, 1, MaxRows);
	return Clamped >= MaxRows ? 0 : Prices[Clamped - 1];
}

bool LOStash::Deposit(FLOProfile& Profile, int64 Amount, int64& OutMoved, FString& OutError)
{
	OutMoved = 0;
	const int64 Room = Capacity(Rows(Profile)) - Profile.Stash;
	const int64 Putting = Amount <= 0 ? FMath::Min(Profile.Currency, Room) : Amount;
	if (Room <= 0)
	{
		OutError = TEXT("The stash is full. Rook can open another row.");
		return false;
	}
	if (Putting <= 0 || Putting > Profile.Currency)
	{
		OutError = TEXT("Not enough cash on you.");
		return false;
	}
	if (Putting > Room)
	{
		OutError = TEXT("That does not fit. Rook can open another row.");
		return false;
	}
	Profile.Currency -= Putting;
	Profile.Stash += Putting;
	OutMoved = Putting;
	return true;
}

bool LOStash::Take(FLOProfile& Profile, int64 Amount, int64& OutMoved, FString& OutError)
{
	OutMoved = 0;
	const int64 Taking = Amount <= 0 ? Profile.Stash : Amount;
	if (Taking <= 0 || Taking > Profile.Stash)
	{
		OutError = TEXT("Not that much in the stash.");
		return false;
	}
	Profile.Stash -= Taking;
	Profile.Currency += Taking;
	OutMoved = Taking;
	return true;
}

bool LOStash::AddRow(FLOProfile& Profile, int64& OutPrice, FString& OutError)
{
	OutPrice = NextRowPrice(Rows(Profile));
	if (OutPrice <= 0)
	{
		OutError = TEXT("Every row is already open.");
		return false;
	}
	if (Profile.Currency < OutPrice)
	{
		OutError = TEXT("Not enough cash on you.");
		return false;
	}
	Profile.Currency -= OutPrice;
	Profile.StashRows = Rows(Profile) + 1;
	return true;
}

int64 LOMoney::Seize(FLOProfile& Profile)
{
	// Chips are cash in another form: they are seized at the same rate, so they are no hiding place.
	const int64 Taken = FMath::Max<int64>(0, int64(double(Profile.Currency) * SeizeRate));
	const int64 Chips = FMath::Max<int64>(0, int64(double(Profile.Chips) * SeizeRate));
	Profile.Currency -= Taken;
	Profile.Chips -= Chips;
	return Taken + Chips;
}

const TArray<FLOBarterDeal>& LOBarter::Deals()
{
	// Our own trades. Inputs are things found on jobs; the tools open the bigger jobs.
	static const TArray<FLOBarterDeal> List = {
		{ TEXT("KeyGreen"), 1, { { TEXT("Wire"), 3 } }, 2000 },
		{ TEXT("KeyBlue"), 1, { { TEXT("KeyGreen"), 1 }, { TEXT("PartsCrate"), 2 } }, 6000 },
		{ TEXT("BreachCharge"), 1, { { TEXT("FuelCan"), 1 }, { TEXT("Wire"), 2 } }, 8000 },
		{ TEXT("Decoder"), 1, { { TEXT("SignalModule"), 3 } }, 10000 },
		{ TEXT("KeyPurple"), 1, { { TEXT("KeyGreen"), 1 }, { TEXT("SignalModule"), 2 } }, 15000 },
		{ TEXT("Drill"), 1, { { TEXT("PartsCrate"), 2 }, { TEXT("PowerCell"), 1 } }, 25000 },
		{ TEXT("HackTablet"), 1, { { TEXT("Decoder"), 1 }, { TEXT("SignalModule"), 1 } }, 30000 },
		{ TEXT("KeyGold"), 1, { { TEXT("KeyPurple"), 1 }, { TEXT("Jewellery"), 3 } }, 50000 },
		{ TEXT("FuseRed"), 1, { { TEXT("FuseT3"), 1 }, { TEXT("PowerCell"), 2 } }, 60000 },
	};
	return List;
}

bool LOBarter::CanMake(const FLOProfile& Profile, const FLOInventoryData& Inventory, int32 Deal, FString& OutError)
{
	if (!Deals().IsValidIndex(Deal))
	{
		OutError = TEXT("No such deal.");
		return false;
	}
	const FLOBarterDeal& D = Deals()[Deal];
	for (const TPair<FName, int32>& Input : D.Inputs)
	{
		if (Inventory.Count(Input.Key) < Input.Value)
		{
			OutError = FString::Printf(TEXT("Missing: %d x %s."), Input.Value - Inventory.Count(Input.Key), *Input.Key.ToString());
			return false;
		}
	}
	if (Profile.Currency < D.Cash)
	{
		OutError = FString::Printf(TEXT("The deal needs $%lld in cash."), D.Cash);
		return false;
	}
	return true;
}

bool LOBarter::Make(FLOProfile& Profile, FLOInventoryData& Inventory, int32 Deal, FString& OutError)
{
	if (!CanMake(Profile, Inventory, Deal, OutError))
	{
		return false;
	}
	const FLOBarterDeal& D = Deals()[Deal];
	FLOInventoryData After = Inventory;
	for (const TPair<FName, int32>& Input : D.Inputs)
	{
		After.Consume(Input.Key, Input.Value);
	}
	if (!After.TryAdd(FLOItemInstance::Make(D.Result, D.Quantity, false)))
	{
		OutError = TEXT("No room in your bag for it.");
		return false;
	}
	Inventory = MoveTemp(After);
	Profile.Currency -= D.Cash;
	return true;
}

bool LOCasino::IsRed(int32 Pocket)
{
	static const int32 Reds[] = { 1, 3, 5, 7, 9, 12, 14, 16, 18, 19, 21, 23, 25, 27, 30, 32, 34, 36 };
	for (const int32 Red : Reds)
	{
		if (Red == Pocket)
		{
			return true;
		}
	}
	return false;
}

bool LOCasino::IsValidBet(ELORouletteBet Bet, int32 Pick)
{
	switch (Bet)
	{
	case ELORouletteBet::Number: return Pick >= 0 && Pick <= 36;
	case ELORouletteBet::Dozen: return Pick >= 0 && Pick <= 2;
	default: return Bet <= ELORouletteBet::High;
	}
}

int32 LOCasino::Multiplier(ELORouletteBet Bet, int32 Pick, int32 Pocket)
{
	if (Pocket < 0 || Pocket > 36 || !IsValidBet(Bet, Pick))
	{
		return 0;
	}
	if (Bet == ELORouletteBet::Number)
	{
		return Pocket == Pick ? 36 : 0;
	}
	if (Pocket == 0)
	{
		return 0; // The green pocket beats every outside bet. That is the house's edge.
	}
	bool bWins = false;
	switch (Bet)
	{
	case ELORouletteBet::Red: bWins = IsRed(Pocket); break;
	case ELORouletteBet::Black: bWins = !IsRed(Pocket); break;
	case ELORouletteBet::Odd: bWins = Pocket % 2 == 1; break;
	case ELORouletteBet::Even: bWins = Pocket % 2 == 0; break;
	case ELORouletteBet::Low: bWins = Pocket <= 18; break;
	case ELORouletteBet::High: bWins = Pocket >= 19; break;
	case ELORouletteBet::Dozen: return (Pocket - 1) / 12 == Pick ? 3 : 0;
	default: break;
	}
	return bWins ? 2 : 0;
}

bool LOCasino::Buy(FLOProfile& Profile, int64 Amount, int64& OutMoved, FString& OutError)
{
	OutMoved = Amount <= 0 ? Profile.Currency : Amount;
	if (OutMoved <= 0 || OutMoved > Profile.Currency)
	{
		OutMoved = 0;
		OutError = TEXT("Not enough cash on you.");
		return false;
	}
	Profile.Currency -= OutMoved;
	Profile.Chips += OutMoved;
	return true;
}

bool LOCasino::CashOut(FLOProfile& Profile, int64 Amount, int64& OutMoved, FString& OutError)
{
	OutMoved = Amount <= 0 ? Profile.Chips : Amount;
	if (OutMoved <= 0 || OutMoved > Profile.Chips)
	{
		OutMoved = 0;
		OutError = TEXT("Not enough chips.");
		return false;
	}
	Profile.Chips -= OutMoved;
	Profile.Currency += OutMoved;
	return true;
}

bool LOCasino::Spin(FLOProfile& Profile, ELORouletteBet Bet, int32 Pick, int64 Stake, int32 Pocket, int64& OutReturned, FString& OutError)
{
	OutReturned = 0;
	if (!IsValidBet(Bet, Pick) || Pocket < 0 || Pocket > 36)
	{
		OutError = TEXT("That bet is not on the table.");
		return false;
	}
	if (Stake < MinStake || Stake > MaxStake)
	{
		OutError = FString::Printf(TEXT("Table limits: $%lld to $%lld a spin."), MinStake, MaxStake);
		return false;
	}
	if (Stake > Profile.Chips)
	{
		OutError = TEXT("Not enough chips. Exchange cash first.");
		return false;
	}
	OutReturned = Stake * Multiplier(Bet, Pick, Pocket);
	Profile.Chips += OutReturned - Stake;
	return true;
}

// ---------------------------------------------------------------- Operation Board

const FName LOBoard::Raids(TEXT("Raids"));
const FName LOBoard::AlarmCuts(TEXT("AlarmCuts"));
const FName LOBoard::Drills(TEXT("Drills"));
const FName LOBoard::GoldRooms(TEXT("GoldRooms"));
const FName LOBoard::Laundered(TEXT("Laundered"));
const FName LOBoard::CellSeconds(TEXT("CellSeconds"));
const FName LOBoard::CasinoWins(TEXT("CasinoWins"));
const FName LOBoard::KeyRooms(TEXT("KeyRooms"));

const TArray<FLOBoardStep>& LOBoard::Steps()
{
	// Our own steps toward the biggest job in the city. The last one is the centre piece.
	static const TArray<FLOBoardStep> List = {
		{ TEXT("Recon"), Raids, 10, TEXT("PatchRecon"), 1 },
		{ TEXT("Hack"), AlarmCuts, 3, TEXT("CharmWire"), 1 },
		{ TEXT("Keys"), KeyRooms, 3, TEXT("CharmKeyring"), 1 },
		{ TEXT("Drill"), Drills, 3, TEXT("MaskDriller"), 2 },
		{ TEXT("Gold"), GoldRooms, 1, TEXT("LiveryIngot"), 2 },
		{ TEXT("Debt"), Laundered, 100000, TEXT("TattooLedger"), 1 },
		{ TEXT("Time"), CellSeconds, 3600, TEXT("MaskSilence"), 1 },
		{ TEXT("Luck"), CasinoWins, 10, TEXT("CharmDice"), 1 },
		{ TEXT("Boss"), NAME_None, 0, TEXT("MaskLastOut"), 5 },
	};
	return List;
}

int64 LOBoard::Feat(const TArray<FLOFeat>& Feats, FName Id)
{
	const FLOFeat* Found = Feats.FindByPredicate([Id](const FLOFeat& F) { return F.Id == Id; });
	return Found ? Found->Value : 0;
}

void LOBoard::AddFeat(FLOProfile& Profile, FName Id, int64 By)
{
	if (Id.IsNone() || By <= 0)
	{
		return;
	}
	FLOFeat* Found = Profile.Feats.FindByPredicate([Id](const FLOFeat& F) { return F.Id == Id; });
	if (!Found)
	{
		Found = &Profile.Feats.AddDefaulted_GetRef();
		Found->Id = Id;
	}
	Found->Value += By;
}

int64 LOBoard::Goal(int32 Step)
{
	if (!Steps().IsValidIndex(Step))
	{
		return 1;
	}
	return Steps()[Step].Feat.IsNone() ? Steps().Num() - 1 : FMath::Max<int64>(1, Steps()[Step].Goal);
}

bool LOBoard::IsClaimed(const TArray<FName>& Cosmetics, int32 Step)
{
	return Steps().IsValidIndex(Step) && Cosmetics.Contains(Steps()[Step].Reward);
}

int64 LOBoard::Progress(const TArray<FLOFeat>& Feats, const TArray<FName>& Cosmetics, int32 Step)
{
	if (!Steps().IsValidIndex(Step))
	{
		return 0;
	}
	if (Steps()[Step].Feat.IsNone())
	{
		int64 Claimed = 0;
		for (int32 i = 0; i < Steps().Num(); ++i)
		{
			Claimed += i != Step && IsClaimed(Cosmetics, i) ? 1 : 0;
		}
		return Claimed;
	}
	return FMath::Min(Feat(Feats, Steps()[Step].Feat), Goal(Step));
}

bool LOBoard::Claim(FLOProfile& Profile, int32 Step, FString& OutError)
{
	if (!Steps().IsValidIndex(Step))
	{
		OutError = TEXT("No such step.");
		return false;
	}
	if (IsClaimed(Profile.Cosmetics, Step))
	{
		OutError = TEXT("Already claimed.");
		return false;
	}
	if (Progress(Profile.Feats, Profile.Cosmetics, Step) < Goal(Step))
	{
		OutError = TEXT("Not done yet.");
		return false;
	}
	Profile.Cosmetics.Add(Steps()[Step].Reward);
	Profile.CompletedExtractions += Steps()[Step].Infamy;
	return true;
}

// ---------------------------------------------------------------- Blackjack

int32 LOBlackjack::Value(const TArray<uint8>& Cards)
{
	int32 Total = 0, Aces = 0;
	for (const uint8 Card : Cards)
	{
		if (Card > 51)
		{
			continue;
		}
		const int32 Rank = Card % 13;
		Total += Rank == 0 ? 11 : FMath::Min(Rank + 1, 10);
		Aces += Rank == 0 ? 1 : 0;
	}
	while (Total > 21 && Aces-- > 0)
	{
		Total -= 10;
	}
	return Total;
}

bool LOBlackjack::IsBlackjack(const TArray<uint8>& Cards)
{
	return Cards.Num() == 2 && Value(Cards) == 21;
}

void LOBlackjack::Shuffle(TArray<uint8>& Shoe, FRandomStream& Rng)
{
	Shoe.Reset(52);
	for (int32 Card = 0; Card < 52; ++Card)
	{
		Shoe.Add(uint8(Card));
	}
	for (int32 i = Shoe.Num() - 1; i > 0; --i)
	{
		Shoe.Swap(i, Rng.RandRange(0, i));
	}
}

namespace
{
	uint8 Draw(TArray<uint8>& Shoe, FRandomStream& Rng)
	{
		if (Shoe.IsEmpty())
		{
			LOBlackjack::Shuffle(Shoe, Rng);
		}
		return Shoe.Pop(EAllowShrinking::No);
	}

	/** Dealer plays out, then the hand is paid. */
	void Settle(FLOProfile& Profile, FLOBlackjackHand& Hand, TArray<uint8>& Shoe, FRandomStream& Rng)
	{
		const int32 Mine = LOBlackjack::Value(Hand.Player);
		const bool bMineBJ = LOBlackjack::IsBlackjack(Hand.Player) && !Hand.bDoubled;
		if (Mine <= 21 && !bMineBJ)
		{
			while (LOBlackjack::Value(Hand.Dealer) < 17)
			{
				Hand.Dealer.Add(Draw(Shoe, Rng));
			}
		}
		const int32 Theirs = LOBlackjack::Value(Hand.Dealer);
		const bool bTheirBJ = LOBlackjack::IsBlackjack(Hand.Dealer);
		int64 Back = 0;
		if (Mine > 21) { Back = 0; }
		else if (bMineBJ && !bTheirBJ) { Back = Hand.Stake + Hand.Stake * 3 / 2; }
		else if (bMineBJ && bTheirBJ) { Back = Hand.Stake; }
		else if (bTheirBJ) { Back = 0; }
		else if (Theirs > 21 || Mine > Theirs) { Back = Hand.Stake * 2; }
		else if (Mine == Theirs) { Back = Hand.Stake; }
		Hand.Returned = Back;
		Hand.bDone = true;
		Profile.Chips += Back;
	}
}

bool LOBlackjack::Act(FLOProfile& Profile, FLOBlackjackHand& Hand, TArray<uint8>& Shoe, ELOBlackjackAction Action, int64 Stake, FRandomStream& Rng, FString& OutError)
{
	FLOProfile P = Profile;
	FLOBlackjackHand H = Hand;
	TArray<uint8> S = Shoe;
	switch (Action)
	{
	case ELOBlackjackAction::Deal:
		if (!H.bDone)
		{
			OutError = TEXT("Finish this hand first.");
			return false;
		}
		if (Stake < LOCasino::MinStake || Stake > LOCasino::MaxStake)
		{
			OutError = FString::Printf(TEXT("Table limits: $%lld to $%lld a hand."), LOCasino::MinStake, LOCasino::MaxStake);
			return false;
		}
		if (Stake > P.Chips)
		{
			OutError = TEXT("Not enough chips. Exchange cash first.");
			return false;
		}
		P.Chips -= Stake;
		Shuffle(S, Rng);
		H.Player.Reset();
		H.Dealer.Reset();
		H.Stake = Stake;
		H.Returned = 0;
		H.bDone = false;
		H.bDoubled = false;
		++H.Round;
		H.Player.Add(Draw(S, Rng));
		H.Dealer.Add(Draw(S, Rng));
		H.Player.Add(Draw(S, Rng));
		H.Dealer.Add(Draw(S, Rng));
		if (IsBlackjack(H.Player) || IsBlackjack(H.Dealer))
		{
			Settle(P, H, S, Rng);
		}
		break;
	case ELOBlackjackAction::Hit:
		if (H.bDone)
		{
			OutError = TEXT("Deal a hand first.");
			return false;
		}
		H.Player.Add(Draw(S, Rng));
		if (Value(H.Player) >= 21)
		{
			Settle(P, H, S, Rng);
		}
		break;
	case ELOBlackjackAction::Stand:
		if (H.bDone)
		{
			OutError = TEXT("Deal a hand first.");
			return false;
		}
		Settle(P, H, S, Rng);
		break;
	case ELOBlackjackAction::Double:
		if (H.bDone || H.Player.Num() != 2)
		{
			OutError = TEXT("Double only on your first two cards.");
			return false;
		}
		if (H.Stake > P.Chips)
		{
			OutError = TEXT("Not enough chips to double.");
			return false;
		}
		P.Chips -= H.Stake;
		H.Stake *= 2;
		H.bDoubled = true;
		H.Player.Add(Draw(S, Rng));
		Settle(P, H, S, Rng);
		break;
	default:
		OutError = TEXT("No such move.");
		return false;
	}
	Profile = MoveTemp(P);
	Hand = MoveTemp(H);
	Shoe = MoveTemp(S);
	return true;
}

FLOBlackjackHand LOBlackjack::Shown(const FLOBlackjackHand& Hand)
{
	FLOBlackjackHand Out = Hand;
	if (!Out.bDone && Out.Dealer.Num() > 1)
	{
		Out.Dealer[1] = 255;
	}
	return Out;
}

bool LOBoard::IsMask(FName Cosmetic)
{
	return Cosmetic.ToString().StartsWith(TEXT("Mask"));
}

FName LOBoard::MaskMesh(FName Cosmetic)
{
	return IsMask(Cosmetic) ? FName(*(TEXT("SM_LO_") + Cosmetic.ToString())) : FName(TEXT("SM_LO_Mask"));
}

bool LOBoard::WearMask(FLOProfile& Profile, FName Cosmetic, FString& OutError)
{
	if (!Cosmetic.IsNone() && (!IsMask(Cosmetic) || !Profile.Cosmetics.Contains(Cosmetic)))
	{
		OutError = TEXT("You have not earned that mask.");
		return false;
	}
	if (Profile.WornMask == Cosmetic)
	{
		OutError = TEXT("Already wearing it.");
		return false;
	}
	Profile.WornMask = Cosmetic;
	return true;
}

FString LOBoard::ExtraKind(FName Cosmetic)
{
	const FString Name = Cosmetic.ToString();
	for (const TCHAR* Kind : { TEXT("Charm"), TEXT("Patch"), TEXT("Tattoo"), TEXT("Livery") })
	{
		if (Name.StartsWith(Kind) && Name.Len() > FCString::Strlen(Kind))
		{
			return Kind;
		}
	}
	return FString();
}

FName LOBoard::Shown(const TArray<FName>& Worn, const TCHAR* Kind)
{
	for (const FName& Id : Worn)
	{
		if (ExtraKind(Id) == Kind)
		{
			return Id;
		}
	}
	return NAME_None;
}

const TArray<FName>& LOBoard::IntakeTattoos()
{
	static const TArray<FName> Ids = { TEXT("PatchRaven"), TEXT("PatchKey"), TEXT("PatchCompass"), TEXT("PatchSerpent") };
	return Ids;
}

bool LOBoard::GiveIntakeTattoo(FLOProfile& Profile, FName Id)
{
	if (!Profile.IntakeTattoo.IsNone() || !IntakeTattoos().Contains(Id))
	{
		return false;
	}
	Profile.IntakeTattoo = Id;
	Profile.Cosmetics.AddUnique(Id);
	if (Shown(Profile.WornExtras, TEXT("Patch")).IsNone())
	{
		Profile.WornExtras.Add(Id);
	}
	return true;
}

bool LOBoard::ToggleExtra(FLOProfile& Profile, FName Cosmetic, FString& OutError)
{
	const FString Kind = ExtraKind(Cosmetic);
	if (Kind.IsEmpty() || !Profile.Cosmetics.Contains(Cosmetic))
	{
		OutError = TEXT("You have not earned that.");
		return false;
	}
	if (Profile.WornExtras.Remove(Cosmetic) > 0)
	{
		return true;
	}
	Profile.WornExtras.RemoveAll([&Kind](const FName& Id) { return ExtraKind(Id) == Kind; });
	Profile.WornExtras.Add(Cosmetic);
	return true;
}
