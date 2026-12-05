#include "Core/LOTypes.h"

DEFINE_LOG_CATEGORY(LogLastOut);

FLOItemInstance FLOItemInstance::Make(FName InItemId, int32 InQuantity, bool bInContested)
{
	FLOItemInstance Item;
	Item.InstanceId = FGuid::NewGuid();
	Item.ItemId = InItemId;
	Item.Quantity = FMath::Max(1, InQuantity);
	Item.bContested = bInContested;
	// Armor comes whole, guns come empty.
	if (const FLOItemRow* Row = ULOGameSettings::FindItem(InItemId))
	{
		Item.Charge = Row->Protection;
	}
	return Item;
}

const FLOItemInstance* FLOInventoryData::Find(const FGuid& Id) const
{
	return Items.FindByPredicate([&Id](const FLOItemInstance& I) { return I.InstanceId == Id; });
}

int32 FLOInventoryData::CountContested() const
{
	int32 Count = Backpack.IsValid() && Backpack.bContested ? 1 : 0;
	for (const FLOItemInstance& Item : Items)
	{
		Count += Item.bContested ? 1 : 0;
	}
	return Count;
}

FIntPoint FLOInventoryData::GetFootprint(const FLOItemInstance& Item)
{
	const FLOItemRow* Row = ULOGameSettings::FindItem(Item.ItemId);
	FIntPoint Size = Row ? Row->GridSize : FIntPoint(1, 1);
	Size.X = FMath::Max(1, Size.X);
	Size.Y = FMath::Max(1, Size.Y);
	return Item.bRotated ? FIntPoint(Size.Y, Size.X) : Size;
}

bool FLOInventoryData::CanPlace(const FLOItemInstance& Item, FIntPoint Pos, bool bRotated) const
{
	FLOItemInstance Probe = Item;
	Probe.bRotated = bRotated;
	const FIntPoint Foot = GetFootprint(Probe);
	// Written to stay safe for any client-supplied position, including overflowing ones.
	if (Pos.X < 0 || Pos.Y < 0 || Pos.X > Size.X - Foot.X || Pos.Y > Size.Y - Foot.Y)
	{
		return false;
	}
	for (const FLOItemInstance& Other : Items)
	{
		if (Other.InstanceId == Item.InstanceId || Other.bEquipped)
		{
			continue;
		}
		const FIntPoint OtherFoot = GetFootprint(Other);
		if (Pos.X < Other.Pos.X + OtherFoot.X && Other.Pos.X < Pos.X + Foot.X &&
			Pos.Y < Other.Pos.Y + OtherFoot.Y && Other.Pos.Y < Pos.Y + Foot.Y)
		{
			return false;
		}
	}
	return true;
}

bool FLOInventoryData::TryAdd(FLOItemInstance Item)
{
	if (!Item.IsValid() || Find(Item.InstanceId) || Backpack.InstanceId == Item.InstanceId)
	{
		return false;
	}
	Item.bEquipped = false;
	for (int32 Rotation = 0; Rotation < 2; ++Rotation)
	{
		for (int32 Y = 0; Y < Size.Y; ++Y)
		{
			for (int32 X = 0; X < Size.X; ++X)
			{
				if (CanPlace(Item, FIntPoint(X, Y), Rotation == 1))
				{
					Item.Pos = FIntPoint(X, Y);
					Item.bRotated = Rotation == 1;
					Items.Add(Item);
					return true;
				}
			}
		}
	}
	return false;
}

bool FLOInventoryData::TryMove(const FGuid& Id, FIntPoint Pos, bool bRotated)
{
	FLOItemInstance* Item = Items.FindByPredicate([&Id](const FLOItemInstance& I) { return I.InstanceId == Id; });
	if (!Item || !CanPlace(*Item, Pos, bRotated))
	{
		return false;
	}
	Item->Pos = Pos;
	Item->bRotated = bRotated;
	Item->bEquipped = false;
	return true;
}

const FLOItemInstance* FLOInventoryData::Worn(ELOGearSlot Slot) const
{
	return Items.FindByPredicate([Slot](const FLOItemInstance& I)
	{
		const FLOItemRow* Row = I.bEquipped ? ULOGameSettings::FindItem(I.ItemId) : nullptr;
		return Row && Row->Slot == Slot;
	});
}

FLOItemInstance* FLOInventoryData::Worn(ELOGearSlot Slot) { return const_cast<FLOItemInstance*>(AsConst(*this).Worn(Slot)); }

bool FLOInventoryData::TryEquipGear(const FGuid& Id)
{
	const FLOItemInstance* Found = Find(Id);
	const FLOItemRow* Row = Found ? ULOGameSettings::FindItem(Found->ItemId) : nullptr;
	if (!Row || Row->Slot == ELOGearSlot::None || Found->bEquipped || Found->bFactionIssue)
	{
		return false;
	}
	FLOInventoryData Next = *this;
	const FLOItemInstance* Old = Next.Worn(Row->Slot);
	const FGuid OldId = Old ? Old->InstanceId : FGuid();
	Next.Items.FindByPredicate([&Id](const FLOItemInstance& I) { return I.InstanceId == Id; })->bEquipped = true;
	if (OldId.IsValid() && !Next.TryUnequipGear(OldId))
	{
		return false;
	}
	*this = MoveTemp(Next);
	return true;
}

bool FLOInventoryData::TryUnequipGear(const FGuid& Id)
{
	const int32 Index = Items.IndexOfByPredicate([&Id](const FLOItemInstance& I) { return I.InstanceId == Id && I.bEquipped; });
	if (Index == INDEX_NONE)
	{
		return false;
	}
	const FLOItemInstance Item = Items[Index];
	Items.RemoveAt(Index);
	if (!TryAdd(Item))
	{
		Items.Insert(Item, Index);
		return false;
	}
	return true;
}

int32 FLOInventoryData::Count(FName ItemId) const
{
	int32 Total = 0;
	for (const FLOItemInstance& Item : Items)
	{
		Total += Item.ItemId == ItemId ? Item.Quantity : 0;
	}
	return Total;
}

bool FLOInventoryData::Consume(FName ItemId, int32 Quantity)
{
	if (Quantity <= 0 || Count(ItemId) < Quantity)
	{
		return false;
	}
	for (int32 Index = Items.Num() - 1; Index >= 0 && Quantity > 0; --Index)
	{
		if (Items[Index].ItemId == ItemId)
		{
			const int32 Taken = FMath::Min(Quantity, Items[Index].Quantity);
			Quantity -= Taken;
			Items[Index].Quantity -= Taken;
			if (Items[Index].Quantity <= 0)
			{
				Items.RemoveAt(Index);
			}
		}
	}
	return true;
}

void FLOInventoryData::RefreshSize(FIntPoint BaseSize)
{
	const FLOItemRow* Row = Backpack.IsValid() ? ULOGameSettings::FindItem(Backpack.ItemId) : nullptr;
	Size = BaseSize + FIntPoint(0, Row ? FMath::Max(0, Row->BackpackRows) : 0);
}

bool FLOInventoryData::TryEquipBackpack(const FGuid& Id, FIntPoint BaseSize)
{
	const FLOItemInstance* Found = Find(Id);
	const FLOItemRow* Row = Found ? ULOGameSettings::FindItem(Found->ItemId) : nullptr;
	if (!Row || Row->BackpackRows <= 0 || Backpack.IsValid())
	{
		return false;
	}
	Backpack = *Found;
	Items.RemoveAll([&Id](const FLOItemInstance& I) { return I.InstanceId == Id; });
	RefreshSize(BaseSize);
	return true;
}

bool FLOInventoryData::TryUnequipBackpack(FIntPoint BaseSize)
{
	if (!Backpack.IsValid())
	{
		return false;
	}
	FLOInventoryData Next = *this;
	const FLOItemInstance Pack = Next.Backpack;
	Next.Backpack = FLOItemInstance();
	Next.RefreshSize(BaseSize);
	for (const FLOItemInstance& Item : Next.Items)
	{
		if (!Item.bEquipped && Item.Pos.Y + GetFootprint(Item).Y > Next.Size.Y)
		{
			return false;
		}
	}
	if (!Next.TryAdd(Pack))
	{
		return false;
	}
	*this = MoveTemp(Next);
	return true;
}

template <typename RowType>
static const RowType* FindRowIn(const TSoftObjectPtr<UDataTable>& Table, FName Id)
{
	const UDataTable* Loaded = Table.LoadSynchronous();
	if (!Loaded)
	{
		UE_LOG(LogLastOut, Error, TEXT("Data table missing: %s"), *Table.ToString());
		return nullptr;
	}
	return Id.IsNone() ? nullptr : Loaded->FindRow<RowType>(Id, TEXT("LastOut"), false);
}

const FLOBlueforRank& ULOGameSettings::GetRank(int32 Index)
{
	static const FLOBlueforRank Default;
	const TArray<FLOBlueforRank>& Ranks = Get().BlueforRanks;
	return Ranks.IsValidIndex(Index) ? Ranks[Index] : Ranks.IsEmpty() ? Default : Ranks[0];
}

const FLOItemRow* ULOGameSettings::FindItem(FName Id) { return FindRowIn<FLOItemRow>(Get().ItemTable, Id); }
const FLOObjectiveRow* ULOGameSettings::FindObjective(FName Id) { return FindRowIn<FLOObjectiveRow>(Get().ObjectiveTable, Id); }
const FLOUnlockRow* ULOGameSettings::FindUnlock(FName Id) { return FindRowIn<FLOUnlockRow>(Get().UnlockTable, Id); }

TArray<FName> ULOGameSettings::GetUnlockIds()
{
	const UDataTable* Table = Get().UnlockTable.LoadSynchronous();
	return Table ? Table->GetRowNames() : TArray<FName>();
}

FLinearColor ULOGameSettings::GetTierColor(int32 Tier)
{
	static const FLinearColor Colors[] = { FLinearColor(0.07f, 0.075f, 0.065f), FLinearColor(0.04f, 0.16f, 0.04f), FLinearColor(0.025f, 0.09f, 0.3f), FLinearColor(0.13f, 0.03f, 0.25f), FLinearColor(0.36f, 0.17f, 0.015f) };
	return Colors[FMath::Clamp(Tier, 0, 4)];
}

const FLOZoneRow& ULOGameSettings::FindZone(FName Id)
{
	static const FLOZoneRow Default;
	const FLOZoneRow* Row = FindRowIn<FLOZoneRow>(Get().ZoneTable, Id);
	return Row ? *Row : Default;
}

int32 ULOGameSettings::GetItemValue(const FLOItemInstance& Item)
{
	const FLOItemRow* Row = FindItem(Item.ItemId);
	return Row && Row->bSellable && !Item.bFactionIssue ? FMath::Max(0, Row->BaseValue) * Item.Quantity : 0;
}
