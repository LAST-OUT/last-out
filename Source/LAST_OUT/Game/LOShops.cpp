#include "Game/LOShops.h"

#include "Engine/DataTable.h"
#include "Player/LOCharacter.h"
#include "Player/LOPlayerController.h"
#include "Player/LOPlayerState.h"
#include "Profile/LOProfile.h"
#include "World/LOShopCounter.h"

#define LOCTEXT_NAMESPACE "LastOut"

static const UDataTable* GetShopTable()
{
	static TSoftObjectPtr<UDataTable> Table(FSoftObjectPath(TEXT("/Game/LastOut/Data/DT_Shops.DT_Shops")));
	return Table.LoadSynchronous();
}

const FLOShopRow* LOShops::FindStore(FName Shop)
{
	const UDataTable* Table = GetShopTable();
	const FLOShopRow* Row = Table && !Shop.IsNone() ? Table->FindRow<FLOShopRow>(Shop, TEXT("LastOut"), false) : nullptr;
	return Row && Row->ItemId.IsNone() ? Row : nullptr;
}

TArray<const FLOShopRow*> LOShops::GetStock(FName Shop)
{
	TArray<const FLOShopRow*> Lines;
	if (const UDataTable* Table = GetShopTable())
	{
		Table->ForeachRow<FLOShopRow>(TEXT("LastOut"), [&Lines, Shop](const FName&, const FLOShopRow& Row)
		{
			if (Row.Shop == Shop && !Row.ItemId.IsNone() && Row.Price > 0)
			{
				Lines.Add(&Row);
			}
		});
	}
	return Lines;
}

const FLOShopRow* LOShops::FindLine(FName Shop, FName ItemId)
{
	for (const FLOShopRow* Line : GetStock(Shop))
	{
		if (Line->ItemId == ItemId)
		{
			return Line;
		}
	}
	return nullptr;
}

int64 LOShops::GetOffer(FName Shop, const FLOItemInstance& Item)
{
	const FLOShopRow* Store = FindStore(Shop);
	// Clean goods only: hot goods go to the Fence, issued and free starter gear can't be cashed in.
	if (!Store || Store->BuyRate <= 0.f || !Item.IsValid() || Item.bContested || Item.bFactionIssue || Item.bStarter || Item.bEquipped)
	{
		return 0;
	}
	return FMath::FloorToInt64(ULOGameSettings::GetItemValue(Item) * double(Store->BuyRate));
}

bool LOShops::Buy(FLOProfile& Profile, FLOInventoryData& Inventory, const FGuid& TradeId, const FLOShopRow& Line, FString& OutError)
{
	if (const FLOTransaction* Done = Profile.FindTransaction(TradeId))
	{
		return Done->Kind == TEXT("Shop");
	}
	if (!TradeId.IsValid() || Line.Price <= 0 || !ULOGameSettings::FindItem(Line.ItemId))
	{
		OutError = TEXT("Not for sale.");
		return false;
	}
	if (!Line.Unlock.IsNone() && !Profile.Unlocks.Contains(Line.Unlock))
	{
		OutError = TEXT("Licensed line: unlock it in Logistics first.");
		return false;
	}
	if (Profile.Currency < Line.Price)
	{
		OutError = TEXT("Not enough cash.");
		return false;
	}
	if (!Inventory.TryAdd(FLOItemInstance::Make(Line.ItemId, FMath::Max(1, Line.Quantity), false)))
	{
		OutError = TEXT("You have no room for that.");
		return false;
	}
	Profile.Currency -= Line.Price;
	FLOTransaction& Record = Profile.Ledger.AddDefaulted_GetRef();
	Record.Id = TradeId;
	Record.Kind = TEXT("Shop");
	Record.Amount = -Line.Price;
	Record.ItemCount = 1;
	return true;
}

bool LOShops::Sell(FLOProfile& Profile, FLOInventoryData& Inventory, const FGuid& TradeId, FName Shop, const FGuid& ItemId, int64& OutPaid, FString& OutError)
{
	OutPaid = 0;
	if (const FLOTransaction* Done = Profile.FindTransaction(TradeId))
	{
		return Done->Kind == TEXT("ShopSale");
	}
	const FLOItemInstance* Item = Inventory.Find(ItemId);
	const int64 Offer = Item ? GetOffer(Shop, *Item) : 0;
	if (!TradeId.IsValid() || Offer <= 0)
	{
		OutError = TEXT("They won't take that.");
		return false;
	}
	Inventory.Items.RemoveAll([&ItemId](const FLOItemInstance& I) { return I.InstanceId == ItemId; });
	Profile.Currency += Offer;
	FLOTransaction& Record = Profile.Ledger.AddDefaulted_GetRef();
	Record.Id = TradeId;
	Record.Kind = TEXT("ShopSale");
	Record.Amount = Offer;
	Record.ItemCount = 1;
	OutPaid = Offer;
	return true;
}

void LOShops::Trade(ALOPlayerController* PC, const FGuid& TradeId, FName Shop, FName ItemId, const FGuid& SellItem)
{
	ALOPlayerState* PS = PC ? PC->GetPlayerState<ALOPlayerState>() : nullptr;
	const APawn* Pawn = PC ? PC->GetPawn() : nullptr;
	ALOShopCounter* Counter = Pawn ? ALOShopCounter::FindNear(PC->GetWorld(), Pawn->GetActorLocation(), Shop, 450.0) : nullptr;
	if (!PS || !Counter || PS->PlayerRole == ELOPlayerRole::Bluefor || PS->bMaskOn)
	{
		return;
	}
	FString Error;
	if (SellItem.IsValid())
	{
		int64 Paid = 0;
		const bool bOk = PS->Commit([&](FLOProfile& P, FLOInventoryData& Inv) { return Sell(P, Inv, TradeId, Shop, SellItem, Paid, Error); }, Error);
		UE_LOG(LogLastOut, Log, TEXT("SHOP SELL %s %s ok=%d paid=%lld %s"), *PS->GetPlayerName(), *Shop.ToString(), bOk, Paid, *Error);
		PC->ClientNotify(bOk ? FText::Format(LOCTEXT("ShopSold", "Sold for ${0}."), FText::AsNumber(Paid)) : FText::FromString(Error));
		return;
	}
	const FLOShopRow* Line = FindLine(Shop, ItemId);
	if (!Line)
	{
		return;
	}
	if (Counter->GetLeft(ItemId) == 0)
	{
		PC->ClientNotify(LOCTEXT("ShopOut", "Sold out. Come back after the restock."));
		return;
	}
	const bool bOk = PS->Commit([&](FLOProfile& P, FLOInventoryData& Inv) { return Buy(P, Inv, TradeId, *Line, Error); }, Error);
	if (bOk)
	{
		Counter->TakeOne(ItemId);
	}
	UE_LOG(LogLastOut, Log, TEXT("SHOP BUY %s %s %s ok=%d %s"), *PS->GetPlayerName(), *Shop.ToString(), *ItemId.ToString(), bOk, *Error);
	if (!bOk)
	{
		PC->ClientNotify(FText::FromString(Error));
	}
}

#undef LOCTEXT_NAMESPACE
