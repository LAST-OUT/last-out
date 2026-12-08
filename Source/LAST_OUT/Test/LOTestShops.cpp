// LAST OUT - unit tests for the street shops (Game/LOShops). Run: Automation RunTests LastOut.Shops
#include "Misc/AutomationTest.h"
#include "Game/LOShops.h"
#include "Profile/LOProfile.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLOShopBuyTest, "LastOut.Shops.Buy", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)
bool FLOShopBuyTest::RunTest(const FString&)
{
	FLOProfile Profile;
	Profile.Currency = 200;
	FLOInventoryData Inv;
	Inv.Size = FIntPoint(4, 2);
	FLOShopRow Line;
	Line.Shop = TEXT("Clinic");
	Line.ItemId = TEXT("MedKit");
	Line.Price = 80;
	Line.Quantity = 1;
	FString Error;
	const FGuid First = FGuid::NewGuid();
	TestTrue(TEXT("Buys with enough cash"), LOShops::Buy(Profile, Inv, First, Line, Error));
	TestEqual(TEXT("Price taken"), Profile.Currency, int64(120));
	TestEqual(TEXT("Item in the bag"), Inv.Count(TEXT("MedKit")), 1);
	TestTrue(TEXT("Same trade again is a no-op success"), LOShops::Buy(Profile, Inv, First, Line, Error));
	TestEqual(TEXT("Not charged twice"), Profile.Currency, int64(120));
	TestEqual(TEXT("Not given twice"), Inv.Count(TEXT("MedKit")), 1);
	Line.Price = 500;
	TestFalse(TEXT("Refuses without the cash"), LOShops::Buy(Profile, Inv, FGuid::NewGuid(), Line, Error));
	Line.Price = 10;
	Line.Unlock = TEXT("Latch1");
	TestFalse(TEXT("Licensed line needs its unlock"), LOShops::Buy(Profile, Inv, FGuid::NewGuid(), Line, Error));
	Profile.Unlocks.Add(TEXT("Latch1"));
	TestTrue(TEXT("Unlocked line sells"), LOShops::Buy(Profile, Inv, FGuid::NewGuid(), Line, Error));
	Line.ItemId = TEXT("PartsCrate");
	Line.Unlock = NAME_None;
	Inv.Size = FIntPoint(2, 1);
	TestFalse(TEXT("Refuses when the bag is full"), LOShops::Buy(Profile, Inv, FGuid::NewGuid(), Line, Error));
	TestEqual(TEXT("Nothing charged for a refused buy"), Profile.Currency, int64(110));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLOShopSellTest, "LastOut.Shops.Sell", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)
bool FLOShopSellTest::RunTest(const FString&)
{
	if (!LOShops::FindStore(TEXT("Pawn")))
	{
		AddWarning(TEXT("DT_Shops is not built yet; sale rules not checked."));
		return true;
	}
	TestTrue(TEXT("Every store has stock"), LOShops::GetStock(TEXT("Clinic")).Num() > 0 && LOShops::GetStock(TEXT("GunStore")).Num() > 0);
	FLOProfile Profile;
	FLOInventoryData Inv;
	Inv.Size = FIntPoint(6, 4);
	const FLOItemInstance Clean = FLOItemInstance::Make(TEXT("Wristwatch"), 1, false);
	const FLOItemInstance Hot = FLOItemInstance::Make(TEXT("GoldChain"), 1, true);
	FLOItemInstance Starter = FLOItemInstance::Make(TEXT("MedKit"), 1, false);
	Starter.bStarter = true;
	Inv.TryAdd(Clean);
	Inv.TryAdd(Hot);
	Inv.TryAdd(Starter);
	TestTrue(TEXT("Pawn shop pays for clean goods"), LOShops::GetOffer(TEXT("Pawn"), Clean) > 0);
	TestEqual(TEXT("No offer for hot goods"), LOShops::GetOffer(TEXT("Pawn"), Hot), int64(0));
	TestEqual(TEXT("No offer for starter gear"), LOShops::GetOffer(TEXT("Pawn"), Starter), int64(0));
	TestEqual(TEXT("The clinic does not buy"), LOShops::GetOffer(TEXT("Clinic"), Clean), int64(0));
	TestTrue(TEXT("Pays under value"), LOShops::GetOffer(TEXT("Pawn"), Clean) < ULOGameSettings::GetItemValue(Clean));
	int64 Paid = 0;
	FString Error;
	const FGuid Trade = FGuid::NewGuid();
	TestTrue(TEXT("Sells"), LOShops::Sell(Profile, Inv, Trade, TEXT("Pawn"), Clean.InstanceId, Paid, Error));
	TestEqual(TEXT("Paid the offer"), Profile.Currency, Paid);
	TestNull(TEXT("Item gone"), Inv.Find(Clean.InstanceId));
	TestTrue(TEXT("Same sale again is a no-op success"), LOShops::Sell(Profile, Inv, Trade, TEXT("Pawn"), Clean.InstanceId, Paid, Error));
	TestEqual(TEXT("Not paid twice"), Profile.Currency, LOShops::GetOffer(TEXT("Pawn"), Clean));
	TestFalse(TEXT("Refuses hot goods"), LOShops::Sell(Profile, Inv, FGuid::NewGuid(), TEXT("Pawn"), Hot.InstanceId, Paid, Error));
	return true;
}

#endif
