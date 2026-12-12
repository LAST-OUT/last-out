// LAST OUT - unit tests for grid and settlement rules. Run: Automation RunTests LastOut
#include "Misc/AutomationTest.h"
#include "World/LOInfra.h"
#include "Net/LOStateService.h"
#include "Profile/LOProfile.h"
#include "Profile/LOSocial.h"
#include "World/LOBase.h"
#include "Game/LOGameMode.h"
#include "Player/LOPlayerState.h"
#include "Engine/Engine.h"
#include "Engine/World.h"

#if WITH_DEV_AUTOMATION_TESTS

static constexpr EAutomationTestFlags LOTestFlags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter;

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLOGridTest, "LastOut.Inventory.Grid", LOTestFlags)
bool FLOGridTest::RunTest(const FString&)
{
	FLOInventoryData Inv;
	Inv.Size = FIntPoint(4, 2);
	const FLOItemInstance Crate = FLOItemInstance::Make(TEXT("PartsCrate"), 1, true);
	TestEqual(TEXT("Parts crate is 2x2"), FLOInventoryData::GetFootprint(Crate), FIntPoint(2, 2));
	TestTrue(TEXT("First crate fits"), Inv.TryAdd(Crate));
	TestFalse(TEXT("Same item id cannot exist twice"), Inv.TryAdd(Crate));
	TestTrue(TEXT("Second crate fits"), Inv.TryAdd(FLOItemInstance::Make(TEXT("PartsCrate"), 1, true)));
	TestFalse(TEXT("Full grid refuses"), Inv.TryAdd(FLOItemInstance::Make(TEXT("MedKit"), 1, true)));
	TestFalse(TEXT("Cannot move onto another item"), Inv.TryMove(Crate.InstanceId, FIntPoint(1, 0), false));
	TestFalse(TEXT("Cannot move outside"), Inv.TryMove(Crate.InstanceId, FIntPoint(MAX_int32, MAX_int32), false));
	TestEqual(TEXT("Contested count"), Inv.CountContested(), 2);

	FLOInventoryData Pack;
	const FLOItemInstance Bag = FLOItemInstance::Make(TEXT("FieldPack"), 1, false);
	TestTrue(TEXT("Pack added"), Pack.TryAdd(Bag));
	TestTrue(TEXT("Pack worn"), Pack.TryEquipBackpack(Bag.InstanceId, FIntPoint(8, 5)));
	TestTrue(TEXT("Grid grew"), Pack.Size.Y > 5);
	TestTrue(TEXT("Pack removed"), Pack.TryUnequipBackpack(FIntPoint(8, 5)));
	TestEqual(TEXT("Grid shrank"), Pack.Size, FIntPoint(8, 5));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLOSmuggleTest, "LastOut.Profile.Smuggle", LOTestFlags)
bool FLOSmuggleTest::RunTest(const FString&)
{
	FLOProfile Profile;
	FLOInventoryData Inv;
	Inv.Size = FIntPoint(8, 6);
	const FLOItemInstance Case = FLOItemInstance::Make(TEXT("WeaponCase"), 1, true);
	const FLOItemInstance Med = FLOItemInstance::Make(TEXT("MedKit"), 1, true);
	Inv.TryAdd(Case);
	Inv.TryAdd(Med);
	const int32 Value = ULOGameSettings::GetItemValue(Case);
	int64 Payout = 0;
	FString Error;
	bool bRepeat = false;
	const FGuid Sale = FGuid::NewGuid();
	TestTrue(TEXT("Only cargo cases count as cargo"), LOSettlement::IsCargo(TEXT("WeaponCase")) && !LOSettlement::IsCargo(TEXT("MedKit")));
	TestTrue(TEXT("The van buys the case"), LOSettlement::Smuggle(Profile, Inv, Sale, 1.1f, Payout, Error, &bRepeat));
	TestEqual(TEXT("Paid at the rate"), Payout, FMath::FloorToInt64(Value * 1.1));
	TestFalse(TEXT("First sale is not a repeat"), bRepeat);
	TestTrue(TEXT("Case gone, medkit kept"), !Inv.Find(Case.InstanceId) && Inv.Find(Med.InstanceId) != nullptr);
	TestEqual(TEXT("Not credited: the cash is a pile on the ground"), Profile.Currency, int64(0));
	TestTrue(TEXT("Retry returns the same payout"), LOSettlement::Smuggle(Profile, Inv, Sale, 1.1f, Payout, Error, &bRepeat) && bRepeat && Payout == FMath::FloorToInt64(Value * 1.1));
	TestFalse(TEXT("Nothing left to sell"), LOSettlement::Smuggle(Profile, Inv, FGuid::NewGuid(), 1.1f, Payout, Error));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLOCargoTest, "LastOut.Vehicles.CargoCases", LOTestFlags)
bool FLOCargoTest::RunTest(const FString&)
{
	// Cargo cases per vehicle (DefaultGame.ini CargoCases): the buggy carries one, the van about four, the truck about ten.
	const FLOVehicleRow* Runner = ULOGameSettings::FindVehicle(TEXT("Runner"));
	const FLOVehicleRow* Hauler = ULOGameSettings::FindVehicle(TEXT("Hauler"));
	const FLOVehicleRow* Bulwark = ULOGameSettings::FindVehicle(TEXT("Bulwark"));
	if (!TestNotNull(TEXT("Runner row"), Runner) || !TestNotNull(TEXT("Hauler row"), Hauler) || !TestNotNull(TEXT("Bulwark row"), Bulwark))
	{
		return false;
	}
	TestTrue(TEXT("Runner < Hauler < Bulwark"), Runner->CargoCases < Hauler->CargoCases && Hauler->CargoCases < Bulwark->CargoCases);
	const FLOItemInstance Case = FLOItemInstance::Make(TEXT("WeaponCase"), 1, true);
	FLOInventoryData Trunk;
	TestTrue(TEXT("Empty buggy takes one case"), LOSettlement::CargoFits(Trunk, Case, Runner->CargoCases));
	Trunk.Items.Add(Case);
	TestFalse(TEXT("Buggy with one case refuses a second"), LOSettlement::CargoFits(Trunk, FLOItemInstance::Make(TEXT("MedicalCargo"), 1, true), Runner->CargoCases));
	TestTrue(TEXT("Non-cargo hot goods still fit"), LOSettlement::CargoFits(Trunk, FLOItemInstance::Make(TEXT("Medkit"), 1, true), Runner->CargoCases));
	TestTrue(TEXT("Van takes three more"), LOSettlement::CargoFits(Trunk, FLOItemInstance::Make(TEXT("ArmouryCrate"), Hauler->CargoCases - 1, true), Hauler->CargoCases));
	TestFalse(TEXT("Van refuses one too many"), LOSettlement::CargoFits(Trunk, FLOItemInstance::Make(TEXT("ArmouryCrate"), Hauler->CargoCases, true), Hauler->CargoCases));
	TestTrue(TEXT("Truck takes a full load"), LOSettlement::CargoFits(FLOInventoryData(), FLOItemInstance::Make(TEXT("WeaponCase"), Bulwark->CargoCases, true), Bulwark->CargoCases));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLOSettlementTest, "LastOut.Profile.Settlement", LOTestFlags)
bool FLOSettlementTest::RunTest(const FString&)
{
	FLOProfile Profile;
	FLOInventoryData Inv;
	const FLOItemInstance Loot = FLOItemInstance::Make(TEXT("MedKit"), 2, true);
	FLOItemInstance Issue = FLOItemInstance::Make(TEXT("BlueforKit"), 1, false);
	Issue.bFactionIssue = true;
	Inv.TryAdd(Loot);
	Inv.TryAdd(Issue);

	LOSettlement::SyncItems(Profile, Inv);
	TestEqual(TEXT("Contested and issued items never persist"), Profile.Items.Num(), 0);

	int64 Payout = 0;
	FString Error;
	TestFalse(TEXT("Contested loot cannot be sold"), LOSettlement::Sell(Profile, Inv, FGuid::NewGuid(), { Loot.InstanceId }, 1.f, Payout, Error));

	const FGuid Extraction = FGuid::NewGuid();
	const FGuid Instance = FGuid::NewGuid();
	int32 Secured = 0;
	TestTrue(TEXT("Extraction succeeds"), LOSettlement::Extract(Profile, Inv, Extraction, Instance, Secured));
	TestEqual(TEXT("One item secured"), Secured, 1);
	TestTrue(TEXT("Retry succeeds"), LOSettlement::Extract(Profile, Inv, Extraction, Instance, Secured));
	TestEqual(TEXT("Retry reports the original result"), Secured, 1);
	TestEqual(TEXT("Retry does not count again"), Profile.CompletedExtractions, 1);
	LOSettlement::SyncItems(Profile, Inv);
	TestEqual(TEXT("Secured item persists"), Profile.Items.Num(), 1);

	FLOInventoryData Duplicate;
	Duplicate.TryAdd(Loot);
	TestTrue(TEXT("Second run settles"), LOSettlement::Extract(Profile, Duplicate, FGuid::NewGuid(), Instance, Secured));
	TestEqual(TEXT("A duplicated item id is not secured again"), Secured, 0);

	const FGuid Sale = FGuid::NewGuid();
	TestTrue(TEXT("Sale succeeds even with a repeated id in the request"), LOSettlement::Sell(Profile, Inv, Sale, { Loot.InstanceId, Loot.InstanceId }, 1.f, Payout, Error));
	TestEqual(TEXT("Paid for the stack once"), Payout, int64(ULOGameSettings::GetItemValue(Loot)));
	const int64 After = Profile.Currency;
	TestTrue(TEXT("Sale retry succeeds"), LOSettlement::Sell(Profile, Inv, Sale, { Loot.InstanceId }, 1.f, Payout, Error));
	TestEqual(TEXT("Sale retry pays nothing more"), Profile.Currency, After);
	TestFalse(TEXT("An extraction id is not a sale id"), LOSettlement::Sell(Profile, Inv, Extraction, { Loot.InstanceId }, 1.f, Payout, Error));
	TestFalse(TEXT("Sold item cannot be sold again"), LOSettlement::Sell(Profile, Inv, FGuid::NewGuid(), { Loot.InstanceId }, 1.f, Payout, Error));

	FLOItemInstance Forged = FLOItemInstance::Make(TEXT("MedKit"), 1, false);
	Forged.ExtractionId = FGuid::NewGuid();
	Inv.TryAdd(Forged);
	TestFalse(TEXT("Unknown extraction cannot be sold"), LOSettlement::Sell(Profile, Inv, FGuid::NewGuid(), { Forged.InstanceId }, 1.f, Payout, Error));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLOLockerTest, "LastOut.Profile.Locker", LOTestFlags)
bool FLOLockerTest::RunTest(const FString&)
{
	FLOProfile Profile;
	FLOInventoryData Inv;
	FString Error;
	FLOLootEntry Entry;
	Entry.ItemId = TEXT("MedKit");
	TestTrue(TEXT("First kit"), LOSettlement::ClaimStarterKit(Profile, Inv, { Entry }, Error));
	TestFalse(TEXT("No second kit"), LOSettlement::ClaimStarterKit(Profile, Inv, { Entry }, Error));
	TestEqual(TEXT("One kit item"), Inv.Items.Num(), 1);

	TestTrue(TEXT("Kit items have their normal value"), ULOGameSettings::GetItemValue(Inv.Items[0]) > 0);

	const FGuid Id = Inv.Items[0].InstanceId;
	const FIntPoint Size(1, 1);
	TestTrue(TEXT("Stored"), LOSettlement::MoveLockerItem(Profile, Inv, Id, true, Size, Error));
	TestFalse(TEXT("Cannot store twice"), LOSettlement::MoveLockerItem(Profile, Inv, Id, true, Size, Error));
	TestTrue(TEXT("In exactly one place"), Inv.Items.IsEmpty() && Profile.Locker.Num() == 1);

	const FLOItemInstance Extra = FLOItemInstance::Make(TEXT("MedKit"), 1, false);
	Inv.TryAdd(Extra);
	TestFalse(TEXT("Full locker refuses"), LOSettlement::MoveLockerItem(Profile, Inv, Extra.InstanceId, true, Size, Error));
	TestTrue(TEXT("Refused item is still carried"), Inv.Find(Extra.InstanceId) != nullptr);
	TestTrue(TEXT("Taken back"), LOSettlement::MoveLockerItem(Profile, Inv, Id, false, Size, Error));
	TestTrue(TEXT("Locker empty again"), Profile.Locker.IsEmpty() && Inv.Items.Num() == 2);

	const FLOItemInstance Hot = FLOItemInstance::Make(TEXT("MedKit"), 1, true);
	Inv.TryAdd(Hot);
	TestFalse(TEXT("Contested loot cannot be stored"), LOSettlement::MoveLockerItem(Profile, Inv, Hot.InstanceId, true, Size, Error));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLOGearTest, "LastOut.Profile.Gear", LOTestFlags)
bool FLOGearTest::RunTest(const FString&)
{
	FString Error;
	const TArray<FName> Ids = ULOGameSettings::GetUnlockIds();
	TestTrue(TEXT("The tree has nodes"), Ids.Num() > 30);
	TSet<FString> Cells;
	for (const FName Id : Ids)
	{
		const FLOUnlockRow* Row = ULOGameSettings::FindUnlock(Id);
		const FString Name = Id.ToString();
		bool bTaken = false;
		Cells.Add(FString::Printf(TEXT("%s %d %d"), *Row->Branch.ToString(), Row->Cell.X, Row->Cell.Y), &bTaken);
		TestFalse(Name + TEXT(" shares a card"), bTaken);
		for (const FName Need : Row->Requires)
		{
			TestTrue(Name + TEXT(" has a real prerequisite"), ULOGameSettings::FindUnlock(Need) != nullptr && Need != Id);
		}
		if (!Row->ItemId.IsNone())
		{
			const FLOItemRow* Item = ULOGameSettings::FindItem(Row->ItemId);
			TestTrue(Name + TEXT(" sells a real item"), Item != nullptr);
			TestTrue(Name + TEXT(" cannot be resold at a profit"), Item && (!Item->bSellable || Item->BaseValue * Row->Quantity < Row->Price));
		}
		TestTrue(Name + TEXT(" vehicle exists"), Row->VehicleId.IsNone() || ULOGameSettings::FindVehicle(Row->VehicleId) != nullptr);
		TestTrue(Name + TEXT(" opens something"), !Row->ItemId.IsNone() || !Row->VehicleId.IsNone() || !Row->RecipeId.IsNone());
	}

	FLOProfile Profile;
	FLOInventoryData Inv;
	Inv.Size = FIntPoint(8, 5);
	TestFalse(TEXT("No money, no unlock"), LOSettlement::Research(Profile, TEXT("LightRounds"), Error));
	Profile.Currency = 5000;
	TestFalse(TEXT("Needs the one before"), LOSettlement::Research(Profile, TEXT("Wasp1"), Error));
	TestTrue(TEXT("First node"), LOSettlement::Research(Profile, TEXT("LightRounds"), Error));
	TestFalse(TEXT("Not twice"), LOSettlement::Research(Profile, TEXT("LightRounds"), Error));
	TestTrue(TEXT("Next node"), LOSettlement::Research(Profile, TEXT("Wasp1"), Error));
	TestFalse(TEXT("Wrong district"), LOSettlement::Research(Profile, TEXT("Wasp2"), Error));
	Profile.HomeTier = 1;
	TestTrue(TEXT("Right district"), LOSettlement::Research(Profile, TEXT("Wasp2"), Error));

	const FGuid Purchase = FGuid::NewGuid();
	const int64 Before = Profile.Currency;
	TestTrue(TEXT("Bought"), LOSettlement::BuyGear(Profile, Inv, Purchase, TEXT("Wasp1"), false, Error));
	TestTrue(TEXT("Retry is harmless"), LOSettlement::BuyGear(Profile, Inv, Purchase, TEXT("Wasp1"), false, Error));
	TestTrue(TEXT("One copy, one price"), Inv.Items.Num() == 1 && Profile.Currency == Before - ULOGameSettings::FindUnlock(TEXT("Wasp1"))->Price);
	TestFalse(TEXT("Locked at home"), LOSettlement::BuyGear(Profile, Inv, FGuid::NewGuid(), TEXT("Armor2"), false, Error));
	TestTrue(TEXT("City sells it dearer"), LOSettlement::BuyGear(Profile, Inv, FGuid::NewGuid(), TEXT("Armor2"), true, Error));
	TestFalse(TEXT("City has no top tier"), LOSettlement::BuyGear(Profile, Inv, FGuid::NewGuid(), TEXT("Armor4"), true, Error));

	const FGuid Gun = Inv.Items[0].InstanceId;
	TestTrue(TEXT("Equipped"), Inv.TryEquipGear(Gun) && Inv.Worn(ELOGearSlot::Primary) && Inv.Worn(ELOGearSlot::Primary)->InstanceId == Gun);
	const FLOItemInstance Second = FLOItemInstance::Make(TEXT("Dockhammer1"), 1, false);
	TestTrue(TEXT("Room for another"), Inv.TryAdd(Second));
	TestTrue(TEXT("Swapped"), Inv.TryEquipGear(Second.InstanceId) && Inv.Worn(ELOGearSlot::Primary)->InstanceId == Second.InstanceId && Inv.Find(Gun));
	TestTrue(TEXT("Put away"), Inv.TryUnequipGear(Second.InstanceId) && !Inv.Worn(ELOGearSlot::Primary) && Inv.Items.Num() == 3);
	TestFalse(TEXT("Food is not gear"), [&Inv]() { const FLOItemInstance Food = FLOItemInstance::Make(TEXT("Rations"), 1, false); return Inv.TryAdd(Food) && Inv.TryEquipGear(Food.InstanceId); }());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLOShiftTest, "LastOut.Profile.Shift", LOTestFlags)
bool FLOShiftTest::RunTest(const FString&)
{
	const FIntPoint Base(8, 5);
	FLOProfile Profile;
	FLOInventoryData Inv;
	Inv.Size = Base;
	const FLOItemInstance Own = FLOItemInstance::Make(TEXT("MedKit"), 1, false);
	Inv.TryAdd(Own);
	LOSettlement::StowPersonal(Profile, Inv, Base);
	TestTrue(TEXT("Nothing personal on duty"), Inv.Items.IsEmpty() && Profile.StowedItems.Num() == 1);

	const FLOItemInstance Evidence = FLOItemInstance::Make(TEXT("MedKit"), 4, true);
	const int64 Pool = ULOGameSettings::GetItemValue(Evidence);
	TestTrue(TEXT("Evidence has value"), Pool > 0);
	Inv.TryAdd(Evidence);
	int64 Share = 0;
	LOSettlement::HandInEvidence(Profile, Inv, 1.f, 3, 0.f, Base, Share);
	TestEqual(TEXT("Split three ways"), Share, Pool / 3);
	TestEqual(TEXT("Nothing lost in the split"), Profile.PendingSalary + Share * 2, Pool);
	TestEqual(TEXT("Not paid yet"), Profile.Currency, int64(0));
	const int64 Owed = Profile.PendingSalary;
	LOSettlement::HandInEvidence(Profile, Inv, 1.f, 3, 0.f, Base, Share);
	TestEqual(TEXT("Same evidence pays once"), Profile.PendingSalary, Owed);

	FLOItemInstance Kit = FLOItemInstance::Make(TEXT("MedKit"), 1, true);
	Kit.bStarter = true;
	Inv.TryAdd(Kit);
	LOSettlement::HandInEvidence(Profile, Inv, 1.f, 1, 0.f, Base, Share);
	TestEqual(TEXT("A confiscated kit adds to the pay"), Profile.PendingSalary, Owed + ULOGameSettings::GetItemValue(Kit));
	const int64 WithKit = Profile.PendingSalary;

	Inv.TryAdd(FLOItemInstance::Make(TEXT("MedKit"), 1, true));
	LOSettlement::HandInEvidence(Profile, Inv, 1.f, 1, 1.f, Base, Share);
	TestTrue(TEXT("Kept goods are not also paid"), Profile.PendingSalaryItems.Num() == 1 && Profile.PendingSalary == WithKit);

	LOSettlement::RestorePersonal(Profile, Inv, Base);
	TestTrue(TEXT("Personal gear back once"), Inv.Items.Num() == 1 && Inv.Find(Own.InstanceId) && Profile.StowedItems.IsEmpty());
	int64 Money = 0, Payout = 0;
	int32 Items = 0;
	FString Error;
	LOSettlement::CollectSalary(Profile, Inv, Money, Items);
	TestTrue(TEXT("Salary collected"), Money == WithKit && Items == 1 && Profile.Currency == WithKit && !Profile.HasSalary());
	LOSettlement::CollectSalary(Profile, Inv, Money, Items);
	TestTrue(TEXT("Salary collected only once"), Money == 0 && Items == 0 && Profile.Currency == WithKit);
	TestTrue(TEXT("Salary goods can be sold"), LOSettlement::Sell(Profile, Inv, FGuid::NewGuid(), { Inv.Items.Last().InstanceId }, 1.f, Payout, Error));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLOKeyTest, "LastOut.Profile.Keys", LOTestFlags)
bool FLOKeyTest::RunTest(const FString&)
{
	TestTrue(TEXT("Plain key"), ULOProfileSubsystem::IsValidKey(TEXT("raider_1")));
	TestFalse(TEXT("Path traversal"), ULOProfileSubsystem::IsValidKey(TEXT("../x")));
	TestFalse(TEXT("Empty"), ULOProfileSubsystem::IsValidKey(TEXT("")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLOSocialTest, "LastOut.Social.Rules", LOTestFlags)
bool FLOSocialTest::RunTest(const FString&)
{
	FLOSocialData D;
	FString E;
	const FDateTime Now = FDateTime::UtcNow();
	using A = ELOSocialAction;
	auto Do = [&](A Action, const TCHAR* Who, const TCHAR* Target = TEXT(""), const TCHAR* Extra = TEXT("")) { return LOSocial::Apply(D, Action, Who, Target, Extra, Now, E); };
	TestFalse(TEXT("No invite, no party"), Do(A::Accept, TEXT("b"), TEXT("a"), TEXT("Party")));
	for (const TCHAR* Who : { TEXT("b"), TEXT("c"), TEXT("d") })
	{
		TestTrue(TEXT("Invite"), Do(A::PartyInvite, TEXT("a"), Who));
		TestTrue(TEXT("Accept"), Do(A::Accept, Who, TEXT("a"), TEXT("Party")));
	}
	TestEqual(TEXT("Party of four"), D.Parties[0].Members.Num(), 4);
	TestFalse(TEXT("No fifth member"), Do(A::PartyInvite, TEXT("a"), TEXT("e")));
	TestFalse(TEXT("Only the leader kicks"), Do(A::PartyKick, TEXT("b"), TEXT("c")));
	TestTrue(TEXT("Leader kicks"), Do(A::PartyKick, TEXT("a"), TEXT("d")));
	TestTrue(TEXT("Clan"), Do(A::ClanCreate, TEXT("a"), TEXT("Night Crew"), TEXT("nc")));
	TestFalse(TEXT("Tag taken"), Do(A::ClanCreate, TEXT("b"), TEXT("Other"), TEXT("NC")));
	TestTrue(TEXT("Clan invite"), Do(A::ClanInvite, TEXT("a"), TEXT("e")));
	TestTrue(TEXT("Clan join"), Do(A::Accept, TEXT("e"), TEXT("a"), TEXT("Clan")));
	TestFalse(TEXT("Members cannot invite"), Do(A::ClanInvite, TEXT("e"), TEXT("f")));
	TestTrue(TEXT("Promote"), Do(A::ClanPromote, TEXT("a"), TEXT("e")));
	TestTrue(TEXT("Clan access crosses parties"), LOSocial::AreAllied(D, TEXT("a"), TEXT("e")) && !D.FindParty(TEXT("e")));
	TestFalse(TEXT("Strangers are not allied"), LOSocial::AreAllied(D, TEXT("d"), TEXT("e")));
	TestTrue(TEXT("Owner leaves"), Do(A::ClanLeave, TEXT("a")));
	TestEqual(TEXT("An admin inherits"), D.Clans[0].Owner, FString(TEXT("e")));
	TestTrue(TEXT("Last one leaves"), Do(A::ClanLeave, TEXT("e")) && D.Clans.IsEmpty());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLOBaseTest, "LastOut.Base.Rules", LOTestFlags)
bool FLOBaseTest::RunTest(const FString&)
{
	FLOSocialData Social;
	FString E;
	const FDateTime Now = FDateTime::UtcNow();
	using A = ELOSocialAction;
	LOSocial::Apply(Social, A::ClanCreate, TEXT("owner"), TEXT("Night Crew"), TEXT("nc"), Now, E);
	LOSocial::Apply(Social, A::ClanInvite, TEXT("owner"), TEXT("member"), TEXT(""), Now, E);
	LOSocial::Apply(Social, A::Accept, TEXT("member"), TEXT("owner"), TEXT("Clan"), Now, E);
	FLOPlotData Plot;
	TestFalse(TEXT("Unowned plots are nobody's"), LOBase::CanUse(Plot, TEXT(""), Social));
	Plot.OwnerKey = TEXT("owner");
	TestTrue(TEXT("Clan member uses it"), LOBase::CanUse(Plot, TEXT("member"), Social));
	TestFalse(TEXT("Plain member cannot sell it"), LOBase::CanManage(Plot, TEXT("member"), Social));
	LOSocial::Apply(Social, A::ClanPromote, TEXT("owner"), TEXT("member"), TEXT(""), Now, E);
	TestTrue(TEXT("Clan admin can"), LOBase::CanManage(Plot, TEXT("member"), Social));
	TestFalse(TEXT("Stranger cannot use it"), LOBase::CanUse(Plot, TEXT("stranger"), Social));
	Plot.bShared = false;
	TestFalse(TEXT("Private means private"), LOBase::CanUse(Plot, TEXT("member"), Social) || LOBase::CanManage(Plot, TEXT("member"), Social));
	TestTrue(TEXT("Owner always"), LOBase::CanUse(Plot, TEXT("owner"), Social) && LOBase::CanManage(Plot, TEXT("owner"), Social));

	const FLORecipe* Recipe = ULOGameSettings::FindRecipe(TEXT("MedKit"));
	if (!TestNotNull(TEXT("Recipe configured"), Recipe))
	{
		return false;
	}
	Plot.Storage.Add(FLOItemInstance::Make(TEXT("Rations"), 4, false));
	TestFalse(TEXT("No workshop, no job"), LOBase::StartJob(Plot, TEXT("MedKit"), Now, E));
	Plot.WorkshopLevel = 1;
	TestTrue(TEXT("Job starts"), LOBase::StartJob(Plot, TEXT("MedKit"), Now, E));
	FLOInventoryData Left;
	Left.Items = Plot.Storage;
	TestEqual(TEXT("Materials used once"), Left.Count(TEXT("Rations")), 1);
	TestFalse(TEXT("Missing materials refused"), LOBase::StartJob(Plot, TEXT("MedKit"), Now, E));
	TestFalse(TEXT("Not done early"), LOBase::FinishJobs(Plot, Now));
	TestTrue(TEXT("Done on time"), LOBase::FinishJobs(Plot, Now + FTimespan::FromSeconds(Recipe->Seconds + 1)));
	TestFalse(TEXT("Done only once"), LOBase::FinishJobs(Plot, Now + FTimespan::FromHours(1)));
	Left.Items = Plot.Storage;
	TestEqual(TEXT("One product"), Left.Count(TEXT("MedKit")), 1);

	FLOTerritoryData Territory;
	TestEqual(TEXT("Nothing before it is taken"), LOBase::TerritoryIncome(Territory, 100, Now), int64(0));
	Territory.LastCollect = Now - FTimespan::FromHours(2);
	TestEqual(TEXT("Two hours"), LOBase::TerritoryIncome(Territory, 100, Now), int64(200));
	Territory.LastCollect = Now - FTimespan::FromDays(9);
	TestEqual(TEXT("Capped at a day"), LOBase::TerritoryIncome(Territory, 100, Now), int64(2400));

	// Security fuses.
	TArray<FName> Fuses;
	TestEqual(TEXT("Bare door"), LOBase::DoorDefence(1, LOBase::FuseDefence(Fuses)), 1);
	Fuses = { TEXT("FuseT1"), TEXT("FuseT3") };
	TestEqual(TEXT("T1 + T3 fuses"), LOBase::FuseDefence(Fuses), 4);
	TestTrue(TEXT("Tier 1 box full at 2"), !LOBase::CanFitFuse(Fuses, TEXT("FuseT2"), 1).IsEmpty());
	TestTrue(TEXT("Tier 2 box has a third socket"), LOBase::CanFitFuse(Fuses, TEXT("FuseRed"), 2).IsEmpty());
	Fuses.Add(TEXT("FuseRed"));
	TestEqual(TEXT("Red adds 5"), LOBase::FuseDefence(Fuses), 9);
	TestTrue(TEXT("One red per box"), !LOBase::CanFitFuse(Fuses, TEXT("FuseRed"), 3).IsEmpty());
	TestTrue(TEXT("Not a fuse"), !LOBase::CanFitFuse({}, TEXT("Decoder"), 3).IsEmpty());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLOMatchTest, "LastOut.State.Match", LOTestFlags)
bool FLOMatchTest::RunTest(const FString&)
{
	using namespace LOMatch;
	const FLocation Hub{ TEXT("BlackPerch"), TEXT("L_BlackPerch"), 4, 1, 3 };
	auto Make = [](const TCHAR* Id, TArray<FString> Players)
	{
		FInstance I;
		I.Id = Id;
		I.Location = TEXT("BlackPerch");
		I.Address = FString(TEXT("addr_")) + Id;
		I.Players = MoveTemp(Players);
		I.bReady = true;
		return I;
	};
	bool bStart = false;
	TArray<FInstance> Copies{ Make(TEXT("A"), { TEXT("p1") }), Make(TEXT("B"), { TEXT("p2"), TEXT("p3"), TEXT("p4") }) };
	TArray<FSeat> Seats;

	// Solo: fullest copy with room.
	TestEqual(TEXT("Solo fills the fullest copy"), Choose(Hub, Copies, Seats, { TEXT("s") }, TEXT("s"), {}, 0.0, bStart), FString(TEXT("B")));
	// A party of two does not fit in B (3 + 2 > 4), so A.
	TestEqual(TEXT("Party needs room for all"), Choose(Hub, Copies, Seats, { TEXT("x"), TEXT("y") }, TEXT("x"), {}, 0.0, bStart), FString(TEXT("A")));
	// Party mate already in B: join them even past the soft cap.
	TestEqual(TEXT("Join the party's copy"), Choose(Hub, Copies, Seats, { TEXT("p2"), TEXT("q") }, TEXT("q"), {}, 0.0, bStart), FString(TEXT("B")));
	// A held seat counts as being there, for the party and for room.
	Seats.Add({ TEXT("m"), TEXT("A"), 60.0 });
	TestEqual(TEXT("Follow a mate on the way"), Choose(Hub, Copies, Seats, { TEXT("m"), TEXT("n") }, TEXT("n"), {}, 0.0, bStart), FString(TEXT("A")));
	TestEqual(TEXT("Seats count"), Count(Copies[0], Seats, 0.0), 2);
	TestEqual(TEXT("Expired seats do not"), Count(Copies[0], Seats, 61.0), 1);
	// Avoid: never the copy just left.
	TestEqual(TEXT("Avoid by address"), Choose(Hub, Copies, Seats, { TEXT("s") }, TEXT("s"), { TEXT("addr_B") }, 0.0, bStart), FString(TEXT("A")));
	// Everything full or avoided: start another, up to Max.
	TestTrue(TEXT("Nothing fits"), Choose(Hub, Copies, Seats, { TEXT("s") }, TEXT("s"), { TEXT("A"), TEXT("B") }, 0.0, bStart).IsEmpty());
	TestTrue(TEXT("Start a copy"), bStart);
	Copies.Add(Make(TEXT("C"), {}));
	Copies.Last().bReady = false;
	Choose(Hub, Copies, Seats, { TEXT("s") }, TEXT("s"), { TEXT("A"), TEXT("B") }, 0.0, bStart);
	TestFalse(TEXT("Max copies reached"), bStart);
	// Stopping and other locations are never chosen.
	Copies[0].bStopping = true;
	Copies[1].Location = TEXT("RavensGate");
	TestTrue(TEXT("Stopping and elsewhere skipped"), Choose(Hub, Copies, Seats, { TEXT("s") }, TEXT("s"), {}, 0.0, bStart).IsEmpty());
	return true;
}


IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLOMoneyTest, "LastOut.Profile.Money", LOTestFlags)
bool FLOMoneyTest::RunTest(const FString&)
{
	FLOProfile P;
	FString E;
	int64 Moved = 0;
	const FDateTime T0(2026, 12, 3, 12, 0, 0);
	TestEqual(TEXT("Base rate"), LOMoney::RatePerHour(0), int64(100000));
	TestEqual(TEXT("T3 machines"), LOMoney::RatePerHour(3), int64(400000));

	TestFalse(TEXT("Cannot load cash you do not have"), LOMoney::Load(P, 100, 0, T0, E));
	P.Currency = 60000;
	TestTrue(TEXT("Load all"), LOMoney::Load(P, 0, 0, T0, E));
	TestEqual(TEXT("Cash moved into the desk"), P.Currency, int64(0));
	TestEqual(TEXT("Desk holds it"), P.WashDirty, int64(60000));
	TestEqual(TEXT("36 min left at base"), LOMoney::SecondsLeft(P), int64(2160));

	LOMoney::Advance(P, T0 + FTimespan::FromMinutes(15));
	TestEqual(TEXT("Half clean after 15 min"), P.WashClean, int64(25000));
	TestFalse(TEXT("No transfer without an account"), LOMoney::Transfer(P, T0 + FTimespan::FromMinutes(15), Moved, E));

	P.Currency = 6000;
	TestFalse(TEXT("Bank refuses the wanted"), LOMoney::OpenAccount(P, true, E));
	TestTrue(TEXT("Account opened"), LOMoney::OpenAccount(P, false, E));
	TestEqual(TEXT("Account cost"), P.Currency, int64(1000));
	TestFalse(TEXT("Only one account"), LOMoney::OpenAccount(P, false, E));

	TestTrue(TEXT("Transfer after an hour"), LOMoney::Transfer(P, T0 + FTimespan::FromHours(1), Moved, E));
	TestEqual(TEXT("Everything clean moved"), Moved, int64(60000));
	TestEqual(TEXT("Bank"), P.Bank, int64(60000));
	TestEqual(TEXT("Desk empty"), P.WashDirty + P.WashClean, int64(0));

	TestFalse(TEXT("Cannot overdraw"), LOMoney::Withdraw(P, 70000, Moved, E));
	TestTrue(TEXT("Withdraw"), LOMoney::Withdraw(P, 10000, Moved, E));
	TestEqual(TEXT("Cash after withdraw"), P.Currency, int64(11000));
	TestEqual(TEXT("Seize a quarter"), LOMoney::Seize(P), int64(2750));
	TestEqual(TEXT("Bank untouched by arrest"), P.Bank, int64(50000));

	// Small steps add up: counting every second for a minute equals counting once.
	FLOProfile Q;
	Q.Currency = 100000;
	LOMoney::Load(Q, 0, 2, T0, E);
	for (int32 S = 1; S <= 60; ++S)
	{
		LOMoney::Advance(Q, T0 + FTimespan::FromSeconds(S));
	}
	TestEqual(TEXT("No rounding loss"), Q.WashClean, int64(200000 / 60));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLORouletteTest, "LastOut.Profile.Roulette", LOTestFlags)
bool FLORouletteTest::RunTest(const FString&)
{
	FLOProfile P;
	FString E;
	int64 Moved = 0;
	int64 Back = 0;
	P.Currency = 20000;
	TestFalse(TEXT("Cannot buy more chips than cash"), LOCasino::Buy(P, 30000, Moved, E));
	TestTrue(TEXT("Buy chips"), LOCasino::Buy(P, 10000, Moved, E));
	TestEqual(TEXT("Chips one for one"), P.Chips, int64(10000));
	TestEqual(TEXT("Cash spent"), P.Currency, int64(10000));

	// Colours and payouts.
	TestTrue(TEXT("1 is red"), LOCasino::IsRed(1));
	TestFalse(TEXT("2 is black"), LOCasino::IsRed(2));
	TestFalse(TEXT("0 is not red"), LOCasino::IsRed(0));
	TestEqual(TEXT("Number pays 35 to 1"), LOCasino::Multiplier(ELORouletteBet::Number, 17, 17), 36);
	TestEqual(TEXT("Number misses"), LOCasino::Multiplier(ELORouletteBet::Number, 17, 18), 0);
	TestEqual(TEXT("Zero on a number bet"), LOCasino::Multiplier(ELORouletteBet::Number, 0, 0), 36);
	TestEqual(TEXT("Zero beats red"), LOCasino::Multiplier(ELORouletteBet::Red, 0, 0), 0);
	TestEqual(TEXT("Zero beats even"), LOCasino::Multiplier(ELORouletteBet::Even, 0, 0), 0);
	TestEqual(TEXT("Red wins on 3"), LOCasino::Multiplier(ELORouletteBet::Red, 0, 3), 2);
	TestEqual(TEXT("Black wins on 4"), LOCasino::Multiplier(ELORouletteBet::Black, 0, 4), 2);
	TestEqual(TEXT("Third dozen on 25"), LOCasino::Multiplier(ELORouletteBet::Dozen, 2, 25), 3);
	TestEqual(TEXT("First dozen misses 13"), LOCasino::Multiplier(ELORouletteBet::Dozen, 0, 13), 0);
	TestEqual(TEXT("High on 19"), LOCasino::Multiplier(ELORouletteBet::High, 0, 19), 2);
	TestEqual(TEXT("Low on 18"), LOCasino::Multiplier(ELORouletteBet::Low, 0, 18), 2);

	// The house edge: over every pocket, a unit on red returns 36 of 37.
	int32 Total = 0;
	for (int32 Pocket = 0; Pocket <= 36; ++Pocket)
	{
		Total += LOCasino::Multiplier(ELORouletteBet::Red, 0, Pocket);
	}
	TestEqual(TEXT("Red returns 36 of 37"), Total, 36);

	// Spins.
	TestFalse(TEXT("Below the limit"), LOCasino::Spin(P, ELORouletteBet::Red, 0, 50, 1, Back, E));
	TestFalse(TEXT("More than the chips"), LOCasino::Spin(P, ELORouletteBet::Red, 0, 20000, 1, Back, E));
	TestFalse(TEXT("Bad number"), LOCasino::Spin(P, ELORouletteBet::Number, 37, 1000, 1, Back, E));
	TestEqual(TEXT("Refused spins change nothing"), P.Chips, int64(10000));
	TestTrue(TEXT("Win on red"), LOCasino::Spin(P, ELORouletteBet::Red, 0, 1000, 1, Back, E));
	TestEqual(TEXT("Red pays back double"), Back, int64(2000));
	TestEqual(TEXT("Chips after a win"), P.Chips, int64(11000));
	TestTrue(TEXT("Lose on a number"), LOCasino::Spin(P, ELORouletteBet::Number, 7, 1000, 8, Back, E));
	TestEqual(TEXT("Nothing back"), Back, int64(0));
	TestEqual(TEXT("Chips after a loss"), P.Chips, int64(10000));

	// Chips are seized like cash, then cash out.
	TestEqual(TEXT("Seize a quarter of cash and chips"), LOMoney::Seize(P), int64(2500 + 2500));
	TestTrue(TEXT("Cash out"), LOCasino::CashOut(P, 0, Moved, E));
	TestEqual(TEXT("All chips back as cash"), P.Currency, int64(7500 + 7500));
	TestEqual(TEXT("No chips left"), P.Chips, int64(0));
	TestFalse(TEXT("Nothing to cash"), LOCasino::CashOut(P, 0, Moved, E));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLOBarterTest, "LastOut.Profile.Barter", LOTestFlags)
bool FLOBarterTest::RunTest(const FString&)
{
	FLOProfile P;
	FLOInventoryData Inv;
	FString E;
	const int32 Green = LOBarter::Deals().IndexOfByPredicate([](const FLOBarterDeal& D) { return D.Result == TEXT("KeyGreen"); });
	TestTrue(TEXT("Green key deal exists"), Green != INDEX_NONE);
	const FLOBarterDeal& Deal = LOBarter::Deals()[Green];
	P.Currency = Deal.Cash;
	Inv.TryAdd(FLOItemInstance::Make(TEXT("Wire"), 2, false));
	TestFalse(TEXT("Short of wire"), LOBarter::Make(P, Inv, Green, E));
	TestEqual(TEXT("Nothing taken on failure"), Inv.Count(TEXT("Wire")), 2);
	Inv.TryAdd(FLOItemInstance::Make(TEXT("Wire"), 2, false));
	P.Currency = Deal.Cash - 1;
	TestFalse(TEXT("Short of cash"), LOBarter::Make(P, Inv, Green, E));
	P.Currency = Deal.Cash + 10;
	TestTrue(TEXT("Deal made"), LOBarter::Make(P, Inv, Green, E));
	TestEqual(TEXT("Key given"), Inv.Count(TEXT("KeyGreen")), 1);
	TestEqual(TEXT("Wire taken"), Inv.Count(TEXT("Wire")), 1);
	TestEqual(TEXT("Cash taken"), P.Currency, int64(10));
	TestFalse(TEXT("Bad deal index"), LOBarter::Make(P, Inv, 99, E));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLOBoardTest, "LastOut.Profile.Board", LOTestFlags)
bool FLOBoardTest::RunTest(const FString&)
{
	FLOProfile P;
	FString E;
	const TArray<FLOBoardStep>& Steps = LOBoard::Steps();
	const int32 Boss = Steps.Num() - 1;
	TestTrue(TEXT("Centre piece is last"), Steps[Boss].Feat.IsNone());
	TestFalse(TEXT("Nothing done yet"), LOBoard::Claim(P, 0, E));
	LOBoard::AddFeat(P, LOBoard::Raids, 4);
	LOBoard::AddFeat(P, LOBoard::Raids, 0);
	LOBoard::AddFeat(P, LOBoard::Raids, -3);
	TestEqual(TEXT("Feats add up, never down"), LOBoard::Feat(P.Feats, LOBoard::Raids), int64(4));
	TestFalse(TEXT("Short of the goal"), LOBoard::Claim(P, 0, E));
	LOBoard::AddFeat(P, LOBoard::Raids, 20);
	TestEqual(TEXT("Progress stops at the goal"), LOBoard::Progress(P.Feats, P.Cosmetics, 0), LOBoard::Goal(0));
	TestTrue(TEXT("Claimed"), LOBoard::Claim(P, 0, E));
	TestTrue(TEXT("Cosmetic kept"), P.Cosmetics.Contains(Steps[0].Reward));
	TestEqual(TEXT("Infamy paid"), P.CompletedExtractions, Steps[0].Infamy);
	TestFalse(TEXT("Paid once"), LOBoard::Claim(P, 0, E));
	TestEqual(TEXT("Infamy paid once"), P.CompletedExtractions, Steps[0].Infamy);
	TestFalse(TEXT("Centre piece needs every step"), LOBoard::Claim(P, Boss, E));
	for (int32 Step = 1; Step < Boss; ++Step)
	{
		LOBoard::AddFeat(P, Steps[Step].Feat, Steps[Step].Goal);
		TestTrue(FString::Printf(TEXT("Step %d claimed"), Step), LOBoard::Claim(P, Step, E));
	}
	TestEqual(TEXT("Centre progress"), LOBoard::Progress(P.Feats, P.Cosmetics, Boss), int64(Boss));
	TestTrue(TEXT("Centre piece claimed"), LOBoard::Claim(P, Boss, E));
	TestEqual(TEXT("Every reward"), P.Cosmetics.Num(), Steps.Num());
	TestFalse(TEXT("Bad step"), LOBoard::Claim(P, 99, E));

	// Rewards on show: one of each kind, toggled, only if earned.
	TestEqual(TEXT("Kind of a charm"), LOBoard::ExtraKind(TEXT("CharmDice")), FString(TEXT("Charm")));
	TestTrue(TEXT("A mask is not an extra"), LOBoard::ExtraKind(TEXT("MaskDriller")).IsEmpty());
	TestTrue(TEXT("Wear a charm"), LOBoard::ToggleExtra(P, TEXT("CharmWire"), E));
	TestTrue(TEXT("Wear a patch"), LOBoard::ToggleExtra(P, TEXT("PatchRecon"), E));
	TestTrue(TEXT("Swap the charm"), LOBoard::ToggleExtra(P, TEXT("CharmDice"), E));
	TestEqual(TEXT("One charm at a time"), LOBoard::Shown(P.WornExtras, TEXT("Charm")), FName(TEXT("CharmDice")));
	TestEqual(TEXT("Patch kept"), LOBoard::Shown(P.WornExtras, TEXT("Patch")), FName(TEXT("PatchRecon")));
	TestTrue(TEXT("Take the charm off"), LOBoard::ToggleExtra(P, TEXT("CharmDice"), E));
	TestTrue(TEXT("No charm"), LOBoard::Shown(P.WornExtras, TEXT("Charm")).IsNone());
	FLOProfile Fresh;
	TestFalse(TEXT("Not earned"), LOBoard::ToggleExtra(Fresh, TEXT("LiveryIngot"), E));
	TestFalse(TEXT("Masks go through WearMask"), LOBoard::ToggleExtra(P, TEXT("MaskDriller"), E));

	// The intake tattoo: picked once at the end of the cutscene, worn as a patch.
	FLOProfile New;
	TestFalse(TEXT("Tattoo not on offer"), LOBoard::GiveIntakeTattoo(New, TEXT("PatchRecon")));
	TestTrue(TEXT("Tattoo given"), LOBoard::GiveIntakeTattoo(New, TEXT("PatchRaven")));
	TestEqual(TEXT("Tattoo worn as the patch"), LOBoard::Shown(New.WornExtras, TEXT("Patch")), FName(TEXT("PatchRaven")));
	TestFalse(TEXT("Tattoo given once"), LOBoard::GiveIntakeTattoo(New, TEXT("PatchKey")));
	TestFalse(TEXT("Second pick not owned"), New.Cosmetics.Contains(FName(TEXT("PatchKey"))));
	FLOProfile Veteran;
	Veteran.Cosmetics.Add(TEXT("PatchRecon"));
	Veteran.WornExtras.Add(TEXT("PatchRecon"));
	TestTrue(TEXT("Veteran gets the tattoo"), LOBoard::GiveIntakeTattoo(Veteran, TEXT("PatchCompass")));
	TestEqual(TEXT("A worn patch stays on"), LOBoard::Shown(Veteran.WornExtras, TEXT("Patch")), FName(TEXT("PatchRecon")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLOBlackjackTest, "LastOut.Profile.Blackjack", LOTestFlags)
bool FLOBlackjackTest::RunTest(const FString&)
{
	// Cards: rank = card % 13 (0 ace, 9 ten, 12 king).
	TestEqual(TEXT("Ace and king"), LOBlackjack::Value({ 0, 12 }), 21);
	TestTrue(TEXT("Two cards to 21 is blackjack"), LOBlackjack::IsBlackjack({ 0, 12 }));
	TestEqual(TEXT("Aces fall back to one"), LOBlackjack::Value({ 0, 13, 8 }), 21);
	TestFalse(TEXT("Three cards to 21 is not blackjack"), LOBlackjack::IsBlackjack({ 0, 13, 8 }));
	TestEqual(TEXT("Faces are ten"), LOBlackjack::Value({ 10, 11, 4 }), 25);
	TestEqual(TEXT("Face-down cards do not count"), LOBlackjack::Value({ 9, 255 }), 10);

	FLOProfile P;
	FLOBlackjackHand H;
	TArray<uint8> Shoe;
	FRandomStream Rng(7);
	FString E;
	TestFalse(TEXT("No chips, no hand"), LOBlackjack::Act(P, H, Shoe, ELOBlackjackAction::Deal, 1000, Rng, E));
	P.Chips = 1000000;
	TestFalse(TEXT("Below the limit"), LOBlackjack::Act(P, H, Shoe, ELOBlackjackAction::Deal, 50, Rng, E));
	TestFalse(TEXT("Nothing to hit"), LOBlackjack::Act(P, H, Shoe, ELOBlackjackAction::Hit, 0, Rng, E));
	int32 Wins = 0, Losses = 0, Pushes = 0;
	for (int32 Round = 0; Round < 300; ++Round)
	{
		const int64 Before = P.Chips;
		TestTrue(TEXT("Deal"), LOBlackjack::Act(P, H, Shoe, ELOBlackjackAction::Deal, 1000, Rng, E));
		TestFalse(TEXT("No second deal mid-hand"), !H.bDone && LOBlackjack::Act(P, H, Shoe, ELOBlackjackAction::Deal, 1000, Rng, E));
		if (!H.bDone)
		{
			const FLOBlackjackHand Seen = LOBlackjack::Shown(H);
			TestEqual(TEXT("Hole card hidden"), int32(Seen.Dealer[1]), 255);
			// Simple player: double on 11, hit below 17.
			if (LOBlackjack::Value(H.Player) == 11)
			{
				TestTrue(TEXT("Double"), LOBlackjack::Act(P, H, Shoe, ELOBlackjackAction::Double, 0, Rng, E));
				TestEqual(TEXT("Doubled hand has three cards"), H.Player.Num(), 3);
			}
			while (!H.bDone && LOBlackjack::Value(H.Player) < 17)
			{
				TestTrue(TEXT("Hit"), LOBlackjack::Act(P, H, Shoe, ELOBlackjackAction::Hit, 0, Rng, E));
			}
			if (!H.bDone)
			{
				TestTrue(TEXT("Stand"), LOBlackjack::Act(P, H, Shoe, ELOBlackjackAction::Stand, 0, Rng, E));
			}
		}
		TestTrue(TEXT("Hand over"), H.bDone);
		TestEqual(TEXT("Chips balance"), P.Chips, Before - H.Stake + H.Returned);
		const bool bPaidRight = H.Returned == 0 || H.Returned == H.Stake || H.Returned == H.Stake * 2 || H.Returned == H.Stake + H.Stake * 3 / 2;
		TestTrue(TEXT("Pays 0, push, even money or 3 to 2"), bPaidRight);
		if (LOBlackjack::Value(H.Player) > 21)
		{
			TestEqual(TEXT("A bust loses"), H.Returned, int64(0));
		}
		else if (!LOBlackjack::IsBlackjack(H.Player) && !LOBlackjack::IsBlackjack(H.Dealer))
		{
			TestTrue(TEXT("Dealer reached 17"), LOBlackjack::Value(H.Dealer) >= 17);
		}
		Wins += H.Returned > H.Stake;
		Pushes += H.Returned == H.Stake;
		Losses += H.Returned < H.Stake;
	}
	TestTrue(TEXT("Some of everything"), Wins > 50 && Losses > 50 && Pushes > 5);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLOStashTest, "LastOut.Profile.CashStash", LOTestFlags)
bool FLOStashTest::RunTest(const FString&)
{
	FLOProfile P;
	FString E;
	int64 Moved = 0;
	TestEqual(TEXT("One row to start"), LOStash::Capacity(LOStash::Rows(P)), int64(150000));
	TestFalse(TEXT("Nothing to stash"), LOStash::Deposit(P, 0, Moved, E));
	P.Currency = 200000;
	TestTrue(TEXT("Stash what fits"), LOStash::Deposit(P, 0, Moved, E));
	TestEqual(TEXT("Filled the row"), P.Stash, int64(150000));
	TestEqual(TEXT("Rest stays on you"), P.Currency, int64(50000));
	TestFalse(TEXT("Full"), LOStash::Deposit(P, 1000, Moved, E));
	TestEqual(TEXT("Arrest leaves the stash"), LOMoney::Seize(P), int64(12500));
	TestEqual(TEXT("Stash untouched"), P.Stash, int64(150000));
	P.Currency = 50000;
	TestFalse(TEXT("Row too dear"), LOStash::AddRow(P, Moved, E));
	P.Currency = 60000;
	TestTrue(TEXT("Second row"), LOStash::AddRow(P, Moved, E));
	TestEqual(TEXT("Row price"), Moved, int64(60000));
	TestEqual(TEXT("Two rows"), LOStash::Rows(P), 2);
	P.Currency = 1000000;
	TestTrue(TEXT("Third row"), LOStash::AddRow(P, Moved, E));
	TestTrue(TEXT("Fourth row"), LOStash::AddRow(P, Moved, E));
	TestFalse(TEXT("No fifth row"), LOStash::AddRow(P, Moved, E));
	TestEqual(TEXT("Paid for rows"), P.Currency, int64(1000000 - 180000 - 450000));
	TestFalse(TEXT("Cannot take more than is there"), LOStash::Take(P, 200000, Moved, E));
	TestTrue(TEXT("Take one stack"), LOStash::Take(P, LOStash::StackSize, Moved, E));
	TestTrue(TEXT("Take all"), LOStash::Take(P, 0, Moved, E));
	TestEqual(TEXT("Took the rest"), Moved, int64(125000));
	TestEqual(TEXT("Empty"), P.Stash, int64(0));
	TestEqual(TEXT("Cash back"), P.Currency, int64(1000000 - 180000 - 450000 + 150000));
	return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLOInfraTest, "LastOut.World.Infra", LOTestFlags)
bool FLOInfraTest::RunTest(const FString&)
{
	for (int32 Seed : { 1, 7, 12345, -99 })
	{
		const TArray<ELOInfraKind> Kinds = LOInfra::Deal(6, Seed);
		TSet<ELOInfraKind> Seen;
		int32 Live = 0;
		for (ELOInfraKind Kind : Kinds)
		{
			if (Kind != ELOInfraKind::None) { ++Live; Seen.Add(Kind); }
		}
		TestEqual(TEXT("Three live sites"), Live, LOInfra::KindCount);
		TestEqual(TEXT("All different"), Seen.Num(), LOInfra::KindCount);
		TestTrue(TEXT("Same seed, same deal"), LOInfra::Deal(6, Seed) == Kinds);
	}
	bool bMoves = false;
	for (int32 Seed = 2; Seed < 20 && !bMoves; ++Seed)
	{
		bMoves = LOInfra::Deal(6, Seed) != LOInfra::Deal(6, 1);
	}
	TestTrue(TEXT("Other seeds deal elsewhere"), bMoves);
	TestEqual(TEXT("Fewer sites than kinds"), LOInfra::Deal(2, 5).Num(), 2);
	// The play test seed: site 3 (behind BY1) is the Armoury.
	int32 Found = 0;
	for (int32 Seed = 1; Seed < 1000 && !Found; ++Seed)
	{
		Found = LOInfra::Deal(6, Seed)[2] == ELOInfraKind::Armoury ? Seed : 0;
	}
	UE_LOG(LogLastOut, Display, TEXT("INFRA test seed for an Armoury at site 3: %d"), Found);
	const uint8 Arms = LOInfra::Bit(ELOInfraKind::Armoury);
	TestEqual(TEXT("Rounds count as arms"), LOInfra::GearRate(Arms, TEXT("AmmoLight")), LOInfra::ShopRate);
	TestEqual(TEXT("Armour is not arms"), LOInfra::GearRate(Arms, TEXT("Armor1")), 1.f);
	TestEqual(TEXT("Quartermaster covers armour"), LOInfra::GearRate(LOInfra::Bit(ELOInfraKind::Quartermaster), TEXT("Armor1")), LOInfra::ShopRate);
	TestFalse(TEXT("None is never a buff"), LOInfra::Has(0xFF, ELOInfraKind::None));
	FLOUnlockRow Row;
	Row.Price = 1000;
	TestEqual(TEXT("Discounted price"), LOSettlement::GetGearPrice(Row, false, LOInfra::ShopRate), 850);
	TestEqual(TEXT("A rate never raises the price"), LOSettlement::GetGearPrice(Row, false, 2.f), 1000);
	return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLOPlanTest, "LastOut.World.HousePlan", LOTestFlags)
bool FLOPlanTest::RunTest(const FString&)
{
	TestEqual(TEXT("T1 slots"), FIntVector(LOPlan::Slots(1, ELOPlanSlot::Furniture), LOPlan::Slots(1, ELOPlanSlot::Container), LOPlan::Slots(1, ELOPlanSlot::Rack)), FIntVector(1, 2, 1));
	TestEqual(TEXT("T3 slots"), FIntVector(LOPlan::Slots(3, ELOPlanSlot::Furniture), LOPlan::Slots(3, ELOPlanSlot::Container), LOPlan::Slots(3, ELOPlanSlot::Rack)), FIntVector(3, 6, 3));
	FLOPlotData Plot;
	Plot.StorageLevel = 1;
	Plot.WorkshopLevel = 1;
	const FIntPoint Base = LOBase::StorageSize(Plot);
	TestTrue(TEXT("Not a crate"), !LOPlan::CanFit(Plot.Plan, TEXT("MedKit"), 1).IsEmpty());
	TestTrue(TEXT("A locker fits"), LOPlan::CanFit(Plot.Plan, TEXT("PlanWallLocker"), 1).IsEmpty());
	Plot.Plan.Add(TEXT("PlanWallLocker"));
	Plot.Plan.Add(TEXT("PlanAmmoCans"));
	TestEqual(TEXT("Containers add rows"), LOBase::StorageSize(Plot).Y, Base.Y + 3);
	TestTrue(TEXT("T1 has two container slots"), !LOPlan::CanFit(Plot.Plan, TEXT("PlanAmmoCans"), 1).IsEmpty());
	TestTrue(TEXT("T2 has four"), LOPlan::CanFit(Plot.Plan, TEXT("PlanAmmoCans"), 2).IsEmpty());
	Plot.Plan.Add(TEXT("PlanWorkbench"));
	TestTrue(TEXT("One workbench per house"), !LOPlan::CanFit(Plot.Plan, TEXT("PlanWorkbench"), 3).IsEmpty());
	TestTrue(TEXT("A tool wall still fits a T2"), LOPlan::CanFit(Plot.Plan, TEXT("PlanToolWall"), 2).IsEmpty());
	Plot.Plan.Add(TEXT("PlanToolWall"));
	TestEqual(TEXT("Tool wall adds jobs"), LOBase::JobSlots(Plot), 4);
	TestEqual(TEXT("Workbench speeds jobs"), LOPlan::Speed(Plot.Plan), 1.25f);
	// Something stored in the bottom row keeps the locker in.
	FLOItemInstance Item = FLOItemInstance::Make(TEXT("Rations"), 1, false);
	Item.Pos = FIntPoint(0, LOBase::StorageSize(Plot).Y - 1);
	Plot.Storage.Add(Item);
	TestTrue(TEXT("Locker held by stored goods"), !LOBase::CanPull(Plot, 0).IsEmpty());
	Plot.Storage.Reset();
	TestTrue(TEXT("Locker comes out when clear"), LOBase::CanPull(Plot, 0).IsEmpty());
	for (int32 I = 0; I < 3; ++I)
	{
		Plot.Jobs.AddDefaulted();
	}
	TestTrue(TEXT("Tool wall held by running jobs"), !LOBase::CanPull(Plot, 3).IsEmpty());
	TestTrue(TEXT("Bad slot"), !LOBase::CanPull(Plot, 9).IsEmpty());
	TestEqual(TEXT("T1 keeps the HESCO"), LOBase::FenceMax(1), 1);
	TestEqual(TEXT("T2 can have wire"), LOBase::FenceMax(2), 2);
	TestEqual(TEXT("Walls top out at 3"), LOBase::FenceMax(7), 3);
	return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLOSafeZoneDamageTest, "LastOut.Rules.SafeZoneDamage", LOTestFlags)
bool FLOSafeZoneDamageTest::RunTest(const FString&)
{
	// Who may hurt whom (ALOGameMode::CanDamage), in the Living Core market and in the open Logistics Belt.
	TestFalse(TEXT("Living Core is a safe zone"), ULOGameSettings::FindZone(TEXT("LivingCore")).bAllowPvP);
	TestTrue(TEXT("Logistics Belt allows PvP"), ULOGameSettings::FindZone(TEXT("LogisticsBelt")).bAllowPvP);
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
	FWorldContext& Context = GEngine->CreateNewWorldContext(EWorldType::Game);
	Context.SetCurrentWorld(World);
	auto Make = [World](ELOPlayerRole Role, bool bMask, bool bHot, FName Zone)
	{
		ALOPlayerState* PS = World->SpawnActor<ALOPlayerState>();
		PS->PlayerRole = Role;
		PS->bMaskOn = bMask;
		PS->bIncidentActive = bHot;
		PS->ZoneId = Zone;
		return PS;
	};
	const FName Core(TEXT("LivingCore")), Belt(TEXT("LogisticsBelt"));
	ALOPlayerState* Shooter = Make(ELOPlayerRole::Raider, true, true, Core);
	ALOPlayerState* Officer = Make(ELOPlayerRole::Bluefor, false, false, Core);
	ALOPlayerState* Seller = Make(ELOPlayerRole::Raider, true, false, Core);
	ALOPlayerState* HotRaider = Make(ELOPlayerRole::Raider, true, true, Core);
	ALOPlayerState* Settler = Make(ELOPlayerRole::Settler, false, false, Core);
	ALOPlayerState* OutSeller = Make(ELOPlayerRole::Raider, true, false, Belt);
	TestFalse(TEXT("Calm masked seller in the market: a Raider cannot hurt them"), ALOGameMode::CanDamage(Shooter, Seller));
	TestFalse(TEXT("Calm masked seller in the market: BLUEFOR cannot hurt them"), ALOGameMode::CanDamage(Officer, Seller));
	TestTrue(TEXT("Hot Raider in the market: BLUEFOR can hurt them"), ALOGameMode::CanDamage(Officer, HotRaider));
	TestTrue(TEXT("Hot Raider can shoot back at BLUEFOR in the market"), ALOGameMode::CanDamage(HotRaider, Officer));
	TestFalse(TEXT("Calm masked player cannot start a fight with BLUEFOR in the market"), ALOGameMode::CanDamage(Seller, Officer));
	TestFalse(TEXT("Protected Settler in the market cannot be hurt"), ALOGameMode::CanDamage(Shooter, Settler));
	TestFalse(TEXT("A Settler never deals damage"), ALOGameMode::CanDamage(Settler, HotRaider));
	TestTrue(TEXT("Outside the safe zone a calm masked player can be hurt"), ALOGameMode::CanDamage(Shooter, OutSeller));
	Settler->CellSeconds = 30;
	TestFalse(TEXT("Nobody hurts a player serving time"), ALOGameMode::CanDamage(Shooter, Settler));
	GEngine->DestroyWorldContext(World);
	World->DestroyWorld(false);
	return true;
}

#endif
