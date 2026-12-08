// LAST OUT - street shops: stock lookups (DT_Shops) and the purchase and sale rules.
#pragma once

#include "CoreMinimal.h"
#include "Core/LOTypes.h"

struct FLOProfile;
class ALOPlayerController;

namespace LOShops
{
	/** A store's header row, or null. */
	LAST_OUT_API const FLOShopRow* FindStore(FName Shop);
	/** The store's stock lines in table order. */
	LAST_OUT_API TArray<const FLOShopRow*> GetStock(FName Shop);
	LAST_OUT_API const FLOShopRow* FindLine(FName Shop, FName ItemId);
	/** What the store pays for this item: 0 when it does not buy it (dirty, issued, starter or worn goods). */
	LAST_OUT_API int64 GetOffer(FName Shop, const FLOItemInstance& Item);
	/** Profile side of a purchase. Idempotent on TradeId. */
	LAST_OUT_API bool Buy(FLOProfile& Profile, FLOInventoryData& Inventory, const FGuid& TradeId, const FLOShopRow& Line, FString& OutError);
	/** Profile side of a sale to the store. Idempotent on TradeId. */
	LAST_OUT_API bool Sell(FLOProfile& Profile, FLOInventoryData& Inventory, const FGuid& TradeId, FName Shop, const FGuid& ItemId, int64& OutPaid, FString& OutError);
	/** Server: buy ItemId, or sell SellItem when it is valid, at the store's counter the player stands at. */
	void Trade(ALOPlayerController* PC, const FGuid& TradeId, FName Shop, FName ItemId, const FGuid& SellItem);
}
