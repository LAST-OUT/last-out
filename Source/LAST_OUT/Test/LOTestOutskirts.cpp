// LAST OUT - two scripted clients in the Outskirts: one builds a base and shares it, the other is let in, leaves and robs it.
#include "Test/LOTestDriver.h"

#include "EngineUtils.h"
#include "Interaction/LOInteraction.h"
#include "Player/LOBody.h"
#include "Player/LOCharacter.h"
#include "Player/LOPlayerController.h"
#include "Player/LOPlayerState.h"
#include "Player/LOUserSettings.h"
#include "Profile/LOProfile.h"
#include "Profile/LOSocial.h"
#include "World/LOBase.h"
#include "World/LOSecurity.h"
#include "World/LOVehicle.h"
#include "World/LOCashPile.h"
#include "World/LOInfra.h"

namespace LOTestOut
{
	static int64 Money = 0;
	static int32 Rows = 0;
	static float Health = 0.f;
	static int32 Count = 0;
	static FVector From = FVector::ZeroVector;
	static int32 Face = 0;
	static int32 Top = 0;
	static int32 Infamy = 0;
}

void ULOTestDriver::BuildOutskirts(bool bBurglar)
{
	// Both clients of one run differ only in this word.
	const FString Mine = bBurglar ? TEXT("burglar") : TEXT("settle");
	const FString Theirs = bBurglar ? TEXT("settle") : TEXT("burglar");
	auto Other = [this, Mine, Theirs]() { return PS()->GetPlayerName().Replace(*Mine, *Theirs); };
	auto FindPlot = [this](FName Id) -> ALOPlot*
	{
		for (TActorIterator<ALOPlot> It(GetWorld()); It; ++It)
		{
			if (It->PlotId == Id) { return *It; }
		}
		return nullptr;
	};
	auto Plot = [FindPlot]() { return FindPlot(TEXT("BY1")); };
	auto Station = [this, Plot](ELOStationKind Kind) -> AActor*
	{
		for (TActorIterator<ALOPlotStation> It(GetWorld()); It; ++It)
		{
			if (It->Plot && It->Plot == Plot() && It->Kind == Kind) { return *It; }
		}
		return nullptr;
	};
	auto MyVehicle = [this]() -> ALOVehicle*
	{
		for (TActorIterator<ALOVehicle> It(GetWorld()); It; ++It)
		{
			if (It->OwnerName == PS()->GetPlayerName()) { return *It; }
		}
		return nullptr;
	};
	auto Pool = [this](double X) -> AActor*
	{
		AActor* Best = nullptr;
		for (TActorIterator<ALOMotorPool> It(GetWorld()); It; ++It)
		{
			if (!Best || FMath::Abs(It->GetActorLocation().X - X) < FMath::Abs(Best->GetActorLocation().X - X)) { Best = *It; }
		}
		return Best;
	};
	auto Beside = [this, MyVehicle]()
	{
		if (const ALOVehicle* Vehicle = MyVehicle())
		{
			PC()->ServerTestTeleport(Vehicle->GetActorTransform().TransformPositionNoScale(FVector(0, 190, 60)));
		}
	};
	auto NearVehicle = [this, MyVehicle]()
	{
		if (!Me() || !MyVehicle() || !ULOInteractionComponent::IsInRange(Me(), MyVehicle(), 0.f)) { return false; }
		Face(MyVehicle());
		return true;
	};

	Step(TEXT("spawned"), []() { ULOUserSettings::Get().InteractMode = ELOInteractMode::Press; ULOUserSettings::Get().InteractKey = EKeys::E; }, [this, Plot]() { return Me() && Plot(); }, 60.0);
	Step(TEXT("O home server remembered"), nullptr, [this]() { return !PS()->HomeWorld.IsEmpty(); });

	if (!bBurglar)
	{
		Step(TEXT("O has money and materials"), [this]()
		{
			PC()->ServerTestGive(TEXT("Rations"), 3, 5000);
			PC()->ServerTestGive(TEXT("Wire"), 1, 0);
		}, [this]() { return PS()->Currency == 5000 && PS()->Inventory.Count(TEXT("Rations")) == 3 && PS()->Inventory.Count(TEXT("Wire")) == 1; });
		GoTo(TEXT("plot post"), Plot);
		Step(TEXT("O E opens the plot page"), [this]() { Tap(EKeys::E); }, [this, Plot]() { return PC()->GetPage() == ELOMenuPage::Plot && PS()->ViewedPlot == Plot(); });
		Step(TEXT("O buys the plot"), [this]() { PC()->ServerPlot(uint8(ELOPlotAction::Buy), NAME_None, FGuid(), FString()); }, [this, Plot]()
		{
			return Plot()->OwnerName == PS()->GetPlayerName() && PS()->bPlotManaged && PS()->Currency == 5000 - Plot()->GetPrice();
		});
		Step(TEXT("O upgrades the workshop"), [this]() { PC()->ServerPlot(uint8(ELOPlotAction::Upgrade), TEXT("Workshop"), FGuid(), FString()); }, [Plot, Station]()
		{
			return Plot()->WorkshopLevel == 1 && Station(ELOStationKind::Workshop) && Station(ELOStationKind::Storage) && Station(ELOStationKind::Door);
		});
		Step(TEXT("menu closed"), [this]() { PC()->SetPage(ELOMenuPage::None); LOTestOut::Money = PS()->Currency; }, [this]() { return PC()->GetPage() == ELOMenuPage::None; });
		GoTo(TEXT("second plot"), [FindPlot]() { return FindPlot(TEXT("BY2")); });
		Step(TEXT("second plot opened"), [this]() { Tap(EKeys::E); }, [this, FindPlot]() { return PS()->ViewedPlot == FindPlot(TEXT("BY2")); });
		After(TEXT("O a second plot is refused"), 1.5, [this]() { PC()->ServerPlot(uint8(ELOPlotAction::Buy), NAME_None, FGuid(), FString()); }, [this, FindPlot]()
		{
			return FindPlot(TEXT("BY2"))->OwnerName.IsEmpty() && PS()->Currency == LOTestOut::Money;
		});
		Step(TEXT("menu closed again"), [this]() { PC()->SetPage(ELOMenuPage::None); }, [this]() { return PC()->GetPage() == ELOMenuPage::None; });

		// Sash window: shut glass stops a shot, open it does not; worked from inside.
		auto Window = [this, Plot]() -> ALOHouseWindow*
		{
			for (TActorIterator<ALOHouseWindow> It(GetWorld()); It; ++It)
			{
				if (It->Plot == Plot() && It->Side == -1) { return *It; }
			}
			return nullptr;
		};
		auto Shot = [this, Window]()
		{
			// A shot from outside, through the opening, into the room.
			const FTransform At = Window()->GetActorTransform();
			FHitResult Hit;
			return GetWorld()->LineTraceSingleByChannel(Hit, At.TransformPositionNoScale(FVector(0, -400, 0)), At.TransformPositionNoScale(FVector(0, 300, 0)), ECC_Visibility) && Hit.GetActor() == Window();
		};
		Step(TEXT("O the house has its windows, shut"), nullptr, [Window, Shot]() { return Window() && !Window()->bOpen && Shot(); }, 20.0);
		Step(TEXT("inside by the window"), [this, Window]() { LOTestOut::From = Window()->GetActorTransform().TransformPositionNoScale(FVector(0, 140, -60)); PC()->ServerTestTeleport(LOTestOut::From); }, [this, Window]()
		{
			if (!Me() || FVector::Dist2D(Me()->GetActorLocation(), LOTestOut::From) > 60.0 || !ULOInteractionComponent::IsInRange(Me(), Window(), 0.f)) { return false; }
			Face(Window());
			return PC()->Candidate.Get() == Window();
		});
		Step(TEXT("O E opens the window: a shot goes through"), [this, Window]()
		{
			UE_LOG(LogLastOut, Display, TEXT("TEST window tap: cand=%s busy=%d page=%d me=%s win=%s"), *GetNameSafe(PC()->Candidate.Get()), Me()->Interaction->IsBusy() ? 1 : 0, int32(PC()->GetPage()), *Me()->GetActorLocation().ToString(), *Window()->GetActorLocation().ToString());
			Face(Window());
			Tap(EKeys::E);
		}, [Window, Shot]() { return Window()->bOpen && !Shot(); });
		auto Ready = [this](TFunction<AActor*()> Target) { return [this, Target]() { Face(Target()); return PC()->Candidate.Get() == Target() && !Me()->Interaction->IsBusy(); }; };
		Step(TEXT("facing the open window"), nullptr, Ready([Window]() -> AActor* { return Window(); }));
		Step(TEXT("O E shuts it again"), [this, Window]() { Face(Window()); Tap(EKeys::E); }, [Window, Shot]() { return !Window()->bOpen && Shot(); });

		// Blinds: a T2 house (BY1 is in the Brickyards) has a cord beside each window.
		auto CordOf = [Window]() -> ALOWindowCord* { return Window() ? Window()->Cord.Get() : nullptr; };
		auto BlindsDown = [Window]() { return Window()->bBlinds && Window()->BlindSlats->IsVisible() && Window()->BlindSlats->GetComponentScale().Z > 1.f; };
		Step(TEXT("O the T2 house has blind cords"), nullptr, [CordOf]() { return CordOf() && CordOf()->Window != nullptr; }, 20.0);
		Step(TEXT("O facing the blind cord"), nullptr, Ready([CordOf]() -> AActor* { return CordOf(); }));
		Step(TEXT("O E pulls the blinds down"), [this, CordOf]() { Face(CordOf()); Tap(EKeys::E); }, BlindsDown);
		Step(TEXT("O blinds stop no bullets"), nullptr, [Window]() { return Window()->BlindSlats->GetCollisionEnabled() == ECollisionEnabled::NoCollision; });
		Step(TEXT("facing the cord again"), nullptr, Ready([CordOf]() -> AActor* { return CordOf(); }));
		Step(TEXT("O E pulls them up again"), [this, CordOf]() { Face(CordOf()); Tap(EKeys::E); }, [Window]() { return !Window()->bBlinds && Window()->BlindSlats->GetComponentScale().Z < 0.2f; });

		GoTo(TEXT("storage"), [Station]() { return Station(ELOStationKind::Storage); });
		Step(TEXT("O E opens the storage"), [this]()
		{
			const ALOPlotStation* Cand = Cast<ALOPlotStation>(PC()->Candidate.Get());
			UE_LOG(LogLastOut, Display, TEXT("TEST storage tap: cand=%s kind=%d page=%d usable=%d me=%s"), *GetNameSafe(PC()->Candidate.Get()), Cand ? int32(Cand->Kind) : -1, int32(PC()->GetPage()), PS()->bPlotUsable ? 1 : 0, *Me()->GetActorLocation().ToString());
			Tap(EKeys::E);
		}, [this]() { return PC()->GetPage() == ELOMenuPage::Storage && PS()->bPlotUsable; });
		Step(TEXT("O stores everything"), [this]()
		{
			const TArray<FLOItemInstance> Items = PS()->Inventory.Items;
			for (const FLOItemInstance& Item : Items) { PC()->ServerPlot(uint8(ELOPlotAction::Store), NAME_None, Item.InstanceId, FString()); }
		}, [this]() { return PS()->Inventory.Items.IsEmpty() && PS()->PlotStorage.Count(TEXT("Rations")) == 3 && PS()->PlotStorage.Count(TEXT("Wire")) == 1; });
		Step(TEXT("O workshop job uses the materials"), [this]() { PC()->ServerPlot(uint8(ELOPlotAction::Craft), TEXT("MedKit"), FGuid(), FString()); }, [this]()
		{
			return PS()->PlotJobs.Num() == 1 && PS()->PlotStorage.Count(TEXT("Rations")) == 0;
		});
		Step(TEXT("O the product arrives in storage"), nullptr, [this]() { return PS()->PlotJobs.IsEmpty() && PS()->PlotStorage.Count(TEXT("MedKit")) == 1; }, 70.0);
		Step(TEXT("storage closed"), [this]() { PC()->SetPage(ELOMenuPage::None); }, [this]() { return PC()->GetPage() == ELOMenuPage::None; });
		Step(TEXT("O N opens the big map"), [this]() { Tap(EKeys::N); }, [this]() { return PC()->GetPage() == ELOMenuPage::Map; });
		Step(TEXT("O N closes it again"), [this]() { Tap(EKeys::N); }, [this]() { return PC()->GetPage() == ELOMenuPage::None; });

		// House Plan: crates slot into a T2 house (2 furniture, 4 containers, 2 racks).
		auto PlanCount = [Plot](const TCHAR* Id) { return Plot()->Plan.FilterByPredicate([Id](const FName& N) { return N == FName(Id); }).Num(); };
		auto Fit = [this](const TCHAR* Id) { PC()->ServerPlot(uint8(ELOPlotAction::FitCrate), FName(Id), FGuid(), FString()); };
		GoTo(TEXT("house plan"), [Station]() { return Station(ELOStationKind::Plan); });
		Step(TEXT("O E opens the House Plan"), [this, Station]() { Face(Station(ELOStationKind::Plan)); Tap(EKeys::E); }, [this]() { return PC()->GetPage() == ELOMenuPage::HousePlan && PS()->bPlotManaged; });
		Step(TEXT("O has crates"), [this]()
		{
			PC()->ServerTestGive(TEXT("PlanWallLocker"), 1, 0);
			PC()->ServerTestGive(TEXT("PlanWorkbench"), 1, 0);
			PC()->ServerTestGive(TEXT("PlanWorkbench"), 1, 0);
		}, [this]() { return PS()->Inventory.Count(TEXT("PlanWallLocker")) == 1 && PS()->Inventory.Count(TEXT("PlanWorkbench")) == 2; });
		Step(TEXT("O a wall locker adds two storage rows"), [this, Fit]() { LOTestOut::Rows = PS()->PlotStorage.Size.Y; Fit(TEXT("PlanWallLocker")); }, [this, PlanCount]()
		{
			return PlanCount(TEXT("PlanWallLocker")) == 1 && PS()->PlotStorage.Size.Y == LOTestOut::Rows + 2 && PS()->Inventory.Count(TEXT("PlanWallLocker")) == 0;
		});
		Step(TEXT("O a workbench slots in"), [Fit]() { Fit(TEXT("PlanWorkbench")); }, [this, PlanCount]() { return PlanCount(TEXT("PlanWorkbench")) == 1 && PS()->Inventory.Count(TEXT("PlanWorkbench")) == 1; });
		After(TEXT("O a second workbench is refused"), 1.5, [Fit]() { Fit(TEXT("PlanWorkbench")); }, [this, PlanCount]() { return PlanCount(TEXT("PlanWorkbench")) == 1 && PS()->Inventory.Count(TEXT("PlanWorkbench")) == 1; });
		Step(TEXT("O the locker comes back out"), [this]()
		{
			const ALOPlot* Here = PS()->ViewedPlot;
			const int32 Slot = Here ? Here->Plan.IndexOfByKey(FName(TEXT("PlanWallLocker"))) : INDEX_NONE;
			PC()->ServerPlot(uint8(ELOPlotAction::PullCrate), FName(*FString::FromInt(Slot)), FGuid(), FString());
		}, [this, PlanCount]() { return PlanCount(TEXT("PlanWallLocker")) == 0 && PS()->Inventory.Count(TEXT("PlanWallLocker")) == 1 && PS()->PlotStorage.Size.Y == LOTestOut::Rows; });
		Step(TEXT("O and goes back in"), [Fit]() { Fit(TEXT("PlanWallLocker")); }, [this, PlanCount]() { return PlanCount(TEXT("PlanWallLocker")) == 1 && PS()->PlotStorage.Size.Y == LOTestOut::Rows + 2; });
		Step(TEXT("spare crate stored"), [this]()
		{
			const FLOItemInstance* Spare = PS()->Inventory.Items.FindByPredicate([](const FLOItemInstance& I) { return I.ItemId == TEXT("PlanWorkbench"); });
			PC()->ServerPlot(uint8(ELOPlotAction::Store), NAME_None, Spare ? Spare->InstanceId : FGuid(), FString());
		}, [this]() { return PS()->Inventory.Count(TEXT("PlanWorkbench")) == 0 && PS()->PlotStorage.Count(TEXT("PlanWorkbench")) == 1; });
		Step(TEXT("house plan closed"), [this]() { PC()->SetPage(ELOMenuPage::None); }, [this]() { return PC()->GetPage() == ELOMenuPage::None; });

		// Yard fence: HESCO comes free; a T2 plot can have barbed wire, which cuts whoever hops it.
		auto Yard = [Plot](const FVector& Local) { return FTransform(Plot()->GetActorRotation(), Plot()->GetActorLocation() - FVector(0, 0, 50)).TransformPosition(Local); };
		Step(TEXT("O the yard has a HESCO fence"), nullptr, [Plot]() { return Plot()->FenceLevel == 1; });
		Step(TEXT("O fence upgraded to barbed wire"), [this]()
		{
			PC()->ServerTestGive(TEXT("Rations"), 1, 20000);
			PC()->ServerPlot(uint8(ELOPlotAction::Upgrade), TEXT("Fence"), FGuid(), FString());
		}, [Plot]() { return Plot()->FenceLevel == 2; });
		After(TEXT("O no concrete wall on a T2 plot"), 1.5, [this]() { PC()->ServerPlot(uint8(ELOPlotAction::Upgrade), TEXT("Fence"), FGuid(), FString()); }, [Plot]() { return Plot()->FenceLevel == 2 && Plot()->GetUpgradePrice(TEXT("Fence")) == 0; });
		Step(TEXT("O hopping the wire cuts you"), [this, Yard]() { LOTestOut::Health = Me()->Health; PC()->ServerTestTeleport(Yard(FVector(-1560, 300, 205))); }, [this]()
		{
			return Me()->Health < LOTestOut::Health && Me()->Health >= LOTestOut::Health - LOBase::WireDamage - 1.f;
		}, 10.0);
		Step(TEXT("back in the yard"), [this, Yard]() { LOTestOut::From = Yard(FVector(-900, 620, 110)); PC()->ServerTestTeleport(LOTestOut::From); }, [this]() { return Me() && FVector::Dist2D(Me()->GetActorLocation(), LOTestOut::From) < 80.0; });

		// Infrastructure: three depots dealt by the world seed (the test server uses seed 1: an Armoury behind BY1).
		Step(TEXT("O three depots stand, all different"), nullptr, [this]()
		{
			TSet<ELOInfraKind> Kinds;
			int32 Sites = 0;
			for (TActorIterator<ALOInfraSite> It(GetWorld()); It; ++It)
			{
				++Sites;
				Kinds.Add(It->Kind);
			}
			return Sites == LOInfra::KindCount && Kinds.Num() == LOInfra::KindCount && !Kinds.Contains(ELOInfraKind::None);
		}, 20.0);
		Step(TEXT("O the house has the Armoury nearby"), nullptr, [this, Plot]()
		{
			return Plot() && LOInfra::Has(Plot()->InfraMask, ELOInfraKind::Armoury) && Plot()->InfraMask == LOInfra::Near(GetWorld(), Plot()->GetActorLocation());
		});
		GoTo(TEXT("own plot post"), Plot);
		Step(TEXT("O E opens the own plot page"), [this]() { Tap(EKeys::E); }, [this, Plot]() { return PC()->GetPage() == ELOMenuPage::Plot && PS()->ViewedPlot == Plot() && PS()->bPlotUsable; });
		Step(TEXT("O unlocks light rounds at home"), [this]() { PC()->ServerTestGive(TEXT("Rations"), 1, 20000); PC()->ServerResearch(TEXT("LightRounds")); }, [this]() { return PS()->Unlocks.Contains(TEXT("LightRounds")); });
		Step(TEXT("O rounds bought at home are 15% off"), [this]() { LOTestOut::Money = PS()->Currency; PC()->ServerBuyGear(FGuid::NewGuid(), TEXT("LightRounds")); }, [this, Plot]()
		{
			const FLOUnlockRow* Row = ULOGameSettings::FindUnlock(TEXT("LightRounds"));
			const float Rate = LOInfra::GearRate(Plot()->InfraMask, Row->ItemId);
			return Rate < 1.f && PS()->Inventory.Count(Row->ItemId) > 0 && PS()->Currency == LOTestOut::Money - LOSettlement::GetGearPrice(*Row, false, Rate);
		});
		Step(TEXT("plot page closed"), [this]() { PC()->SetPage(ELOMenuPage::None); }, [this]() { return PC()->GetPage() == ELOMenuPage::None; });

		// Laundering desk: comes with the house; cash goes in, transfer waits for a bank account.
		GoTo(TEXT("laundering desk"), [Station]() { return Station(ELOStationKind::Desk); });
		Step(TEXT("O E opens the laundering desk"), [this, Station]() { LOTestOut::Money = PS()->Currency; Face(Station(ELOStationKind::Desk)); Tap(EKeys::E); }, [this]() { return PC()->GetPage() == ELOMenuPage::Money && PC()->MoneyPlace == ELOMoneyPlace::Desk; });
		Step(TEXT("O loads cash into the counting machines"), [this]() { PC()->ServerMoney(uint8(ELOMoneyAction::Load), 100); }, [this]()
		{
			return PS()->Currency == LOTestOut::Money - 100 && PS()->WashDirty + PS()->WashClean == 100;
		});
		After(TEXT("O transfer refused without a bank account"), 1.5, [this]() { PC()->ServerMoney(uint8(ELOMoneyAction::Transfer), 0); }, [this]() { return !PS()->bBankAccount && PS()->Bank == 0; });
		Step(TEXT("desk closed"), [this]() { PC()->SetPage(ELOMenuPage::None); LOTestOut::Money = PS()->Currency; }, [this]() { return PC()->GetPage() == ELOMenuPage::None; });

		// Wardrobe: a new shirt, and the face stays.
		GoTo(TEXT("wardrobe"), [Station]() { return Station(ELOStationKind::Wardrobe); });
		Step(TEXT("O E opens the wardrobe"), [this]() { Tap(EKeys::E); }, [this]() { return PC()->GetPage() == ELOMenuPage::Wardrobe; });
		Step(TEXT("O wears a new shirt"), [this]()
		{
			FLOStyle Wanted = FLOStyle::Unpack(PS()->Style);
			LOTestOut::Face = Wanted.Face;
			Wanted.Top = Wanted.Top == 3 ? 4 : 3;
			Wanted.Face = Wanted.Face == 1 ? 2 : 1;  // ignored: the face is not changed here
			LOTestOut::Top = Wanted.Top;
			PC()->ServerWardrobe(Wanted.Pack());
		}, [this]() { const FLOStyle Now = FLOStyle::Unpack(PS()->Style); return Now.Top == LOTestOut::Top && Now.Face == LOTestOut::Face; });
		Step(TEXT("wardrobe closed"), [this]() { PC()->SetPage(ELOMenuPage::None); }, [this]() { return PC()->GetPage() == ELOMenuPage::None; });

		// Operation Board: lifetime feats pay a permanent cosmetic and Infamy, once.
		GoTo(TEXT("operation board"), [Station]() { return Station(ELOStationKind::Board); });
		Step(TEXT("O E opens the Operation Board"), [this]() { Tap(EKeys::E); }, [this]() { return PC()->GetPage() == ELOMenuPage::Board; });
		After(TEXT("O an unfinished step pays nothing"), 1.5, [this]() { LOTestOut::Infamy = PS()->CompletedExtractions; PC()->ServerClaimBoard(0); }, [this]()
		{
			return PS()->Cosmetics.IsEmpty() && PS()->CompletedExtractions == LOTestOut::Infamy;
		});
		Step(TEXT("O ten raids on record"), [this]() { PC()->ServerTestFeat(LOBoard::Raids, 10); }, [this]() { return LOBoard::Feat(PS()->Feats, LOBoard::Raids) >= 10; });
		Step(TEXT("O claims the recon patch"), [this]() { PC()->ServerClaimBoard(0); }, [this]()
		{
			return PS()->Cosmetics.Contains(LOBoard::Steps()[0].Reward) && PS()->CompletedExtractions == LOTestOut::Infamy + LOBoard::Steps()[0].Infamy;
		});
		After(TEXT("O a reward is paid once"), 1.5, [this]() { PC()->ServerClaimBoard(0); }, [this]()
		{
			return PS()->Cosmetics.Num() == 1 && PS()->CompletedExtractions == LOTestOut::Infamy + LOBoard::Steps()[0].Infamy;
		});
		Step(TEXT("board closed"), [this]() { PC()->SetPage(ELOMenuPage::None); }, [this]() { return PC()->GetPage() == ELOMenuPage::None; });

		Step(TEXT("G invites the other player to a party"), [this, Other]() { PC()->ServerSocial(uint8(ELOSocialAction::PartyInvite), Other(), FString()); }, [this, Other]() { return PS()->PartyMembers.Contains(Other()); }, 60.0);
		Step(TEXT("G the other player leaves the party"), nullptr, [this, Other]() { return !PS()->PartyMembers.Contains(Other()); }, 90.0);

		// Out of the way, and still a witness.
		GoTo(TEXT("motor pool"), [Pool]() { return Pool(-2500.0); });
		Step(TEXT("V borrows a vehicle"), [this]() { PC()->ServerVehicle(TEXT("Runner"), false); }, [MyVehicle]() { return MyVehicle() != nullptr; });
		Step(TEXT("V beside the vehicle"), Beside, NearVehicle);
		Step(TEXT("V E gets in"), [this]() { Tap(EKeys::E); }, [this, MyVehicle]() { return Me()->Vehicle && Me()->Vehicle == MyVehicle() && Me()->VehicleSeat == 0; });
		Step(TEXT("V drives forward"), [this, MyVehicle]() { LOTestOut::From = MyVehicle()->GetActorLocation(); Key(EKeys::W, true); }, [this, MyVehicle]()
		{
			return MyVehicle() && FVector::Dist2D(MyVehicle()->GetActorLocation(), LOTestOut::From) > 1200.0 && FVector::Dist2D(Me()->GetActorLocation(), MyVehicle()->GetActorLocation()) < 200.0;
		}, 15.0);
		After(TEXT("V stays on the road"), 2.0, [this]() { Key(EKeys::W, false); }, [MyVehicle]() { return MyVehicle() && FMath::Abs(MyVehicle()->GetActorLocation().Z - 85.0) < 60.0; });
		Step(TEXT("V E gets out"), [this]() { Tap(EKeys::E); }, [this]() { return Me() && !Me()->Vehicle; });
		After(TEXT("V can walk again"), 1.5, [this]() { LOTestOut::From = Me()->GetActorLocation(); Key(EKeys::S, true); }, [this]() { return FVector::Dist2D(Me()->GetActorLocation(), LOTestOut::From) > 100.0; });
		Step(TEXT("stopped"), [this]() { Key(EKeys::S, false); }, []() { return true; });

		Step(TEXT("R sees the door breached"), nullptr, [Plot]() { return Plot()->IsBreached(); }, 150.0);
		Step(TEXT("R something was taken from the storage"), nullptr, [this]() { return PS()->PlotStorage.Items.Num() == 2; }, 60.0);

		// Smuggler's van: a resident sells a cargo case; the cash lands at their feet.
		auto Van = [this]() { return FindNamed(ALOSmugglerVan::StaticClass(), NAME_None); };
		auto MyPile = [this]() -> ALOCashPile*
		{
			for (TActorIterator<ALOCashPile> It(GetWorld()); It; ++It)
			{
				if (It->SellerName == PS()->GetPlayerName()) { return *It; }
			}
			return nullptr;
		};
		Step(TEXT("O has a cargo case"), [this]() { PC()->ServerTestGive(TEXT("WeaponCase"), 1, 0); }, [this]() { return PS()->Inventory.Count(TEXT("WeaponCase")) == 1; });
		GoTo(TEXT("smuggler's van"), Van, [this, Van]() { return PC()->Candidate.Get() == Van(); });
		Step(TEXT("O E opens the smuggler's van"), [this]() { Tap(EKeys::E); }, [this]() { return PC()->GetPage() == ELOMenuPage::Smuggler; });
		Step(TEXT("O the van buys the case, cash on the ground"), [this]() { LOTestOut::Money = PS()->Currency; PC()->ServerSmuggle(FGuid::NewGuid()); }, [this, MyPile]()
		{
			return PS()->Inventory.Count(TEXT("WeaponCase")) == 0 && PC()->bLastSaleOk && PC()->LastPayout > 0 && MyPile() && MyPile()->Amount == PC()->LastPayout && PS()->Currency == LOTestOut::Money;
		});
		Step(TEXT("O takes the van's cash"), [this, MyPile]() { PC()->SetPage(ELOMenuPage::None); Me()->Interaction->InputPressed(MyPile()); }, [this, MyPile]()
		{
			return !MyPile() && PS()->Currency == LOTestOut::Money + PC()->LastPayout;
		}, 15.0);
		return;
	}

	Step(TEXT("G party invite arrives"), nullptr, [this, Other]() { return PS()->SocialInvites.Contains(TEXT("Party:") + Other()); }, 240.0);
	Step(TEXT("G joins the party"), [this, Other]() { PC()->ServerSocial(uint8(ELOSocialAction::Accept), Other(), TEXT("Party")); }, [this, Other]() { return PS()->PartyMembers.Contains(Other()); });
	GoTo(TEXT("shared storage"), [Station]() { return Station(ELOStationKind::Storage); });
	// The settler left a medkit, the spare wire and a spare workbench crate in it.
	Step(TEXT("G party member can open the storage"), [this, Station]() { Face(Station(ELOStationKind::Storage)); Tap(EKeys::E); }, [this]() { return PC()->GetPage() == ELOMenuPage::Storage && PS()->bPlotUsable && PS()->PlotStorage.Items.Num() == 3; });
	After(TEXT("G party member cannot sell the base"), 1.5, [this]() { PC()->ServerPlot(uint8(ELOPlotAction::Sell), NAME_None, FGuid(), FString()); }, [this, Plot, Other]() { return Plot()->OwnerName == Other() && !PS()->bPlotManaged; });
	Step(TEXT("G leaves the party"), [this]() { PC()->SetPage(ELOMenuPage::None); PC()->ServerSocial(uint8(ELOSocialAction::PartyLeave), FString(), FString()); }, [this]() { return PS()->PartyMembers.IsEmpty() || PS()->PartyMembers.Num() == 1; });
	After(TEXT("G a stranger cannot open the storage"), 2.0, [this]() { Tap(EKeys::E); }, [this]() { return PC()->GetPage() == ELOMenuPage::None && PS()->PlotStorage.Items.IsEmpty(); });

	GoTo(TEXT("Ridge motor pool"), [Pool]() { return Pool(3500.0); });
	Step(TEXT("V borrows a vehicle"), [this]() { PC()->ServerVehicle(TEXT("Runner"), false); }, [MyVehicle]() { return MyVehicle() != nullptr; });

	GoTo(TEXT("base door"), [Station]() { return Station(ELOStationKind::Door); });
	Step(TEXT("masked"), [this]() { Tap(EKeys::M); }, [this]() { return PS()->bMaskOn; });
	After(TEXT("R no decoder, no breach"), 1.5, [this]() { Tap(EKeys::E); }, [this, Plot]() { return !Me()->Interaction->IsBusy() && !Plot()->IsBreached() && !PS()->bIncidentActive; });
	Step(TEXT("R has a decoder"), [this]() { PC()->ServerTestGive(TEXT("Decoder"), 1, 0); }, [this]() { return PS()->Inventory.Count(TEXT("Decoder")) == 1; });
	Step(TEXT("R breaching starts an incident"), [this]() { Tap(EKeys::E); }, [this]() { return Me()->Interaction->IsBusy() && PS()->bIncidentActive; });
	Step(TEXT("R door breached, decoder used up"), nullptr, [this, Plot]() { return Plot()->IsBreached() && PS()->Inventory.Count(TEXT("Decoder")) == 0; }, 40.0);
	GoTo(TEXT("storage to rob"), [Station]() { return Station(ELOStationKind::Storage); });
	Step(TEXT("R steals one contested item"), [this]() { Tap(EKeys::E); }, [this]() { return PS()->Inventory.CountContested() == 1; });

	Step(TEXT("V beside the vehicle"), Beside, NearVehicle);
	Step(TEXT("V T opens the trunk"), [this]() { Tap(EKeys::T); }, [this, MyVehicle]() { return PC()->GetPage() == ELOMenuPage::Trunk && PC()->TrunkVehicle.Get() == MyVehicle(); });
	Step(TEXT("V hot goods go into the trunk"), [this, MyVehicle]() { PC()->ServerTrunk(MyVehicle(), PS()->Inventory.Items[0].InstanceId, true); }, [this, MyVehicle]() { return PS()->Inventory.Items.IsEmpty() && MyVehicle()->Trunk.Items.Num() == 1; });
	Step(TEXT("V and out again"), [this, MyVehicle]() { PC()->ServerTrunk(MyVehicle(), MyVehicle()->Trunk.Items[0].InstanceId, false); }, [this, MyVehicle]() { return PS()->Inventory.CountContested() == 1 && MyVehicle()->Trunk.Items.IsEmpty(); });
	Step(TEXT("trunk closed"), [this]() { PC()->SetPage(ELOMenuPage::None); }, [this]() { return PC()->GetPage() == ELOMenuPage::None; });

	GoTo(TEXT("dead drop"), [this]() { return FindNamed(ALOStash::StaticClass(), NAME_None); });
	Step(TEXT("R dead drop secures the loot and ends the heat"), [this]() { Tap(EKeys::E); }, [this]()
	{
		return PS()->IsProtectedSettler() && PS()->Inventory.Items.Num() == 1 && PS()->Inventory.CountContested() == 0 && PS()->Heat <= 0.f;
	}, 20.0);

	auto Kiln = [this]() -> ALOTerritory*
	{
		for (TActorIterator<ALOTerritory> It(GetWorld()); It; ++It)
		{
			if (It->TerritoryId == TEXT("Kiln")) { return *It; }
		}
		return nullptr;
	};
	GoTo(TEXT("the Kiln"), Kiln);
	After(TEXT("T taking territory needs a mask"), 1.5, [this]() { Tap(EKeys::E); }, [this, Kiln]() { return !Me()->Interaction->IsBusy() && Kiln()->OwnerName.IsEmpty(); });
	Step(TEXT("masked for the Kiln"), [this]() { Tap(EKeys::M); }, [this]() { return PS()->bMaskOn; });
	Step(TEXT("T takes the Kiln"), [this]() { Tap(EKeys::E); }, [this, Kiln]() { return Kiln()->OwnerName == PS()->GetPlayerName() && Kiln()->IsHeldBy(PS()); }, 25.0);

	// The other player's house window cannot be worked from outside.
	auto Window = [this, Plot]() -> ALOHouseWindow*
	{
		for (TActorIterator<ALOHouseWindow> It(GetWorld()); It; ++It)
		{
			if (It->Plot == Plot() && It->Side == -1) { return *It; }
		}
		return nullptr;
	};
	Step(TEXT("outside the house window"), [this, Window]() { LOTestOut::From = Window()->GetActorTransform().TransformPositionNoScale(FVector(0, -150, -60)); PC()->ServerTestTeleport(LOTestOut::From); }, [this, Window]()
	{
		if (!Me() || !Window() || FVector::Dist2D(Me()->GetActorLocation(), LOTestOut::From) > 60.0 || !ULOInteractionComponent::IsInRange(Me(), Window(), 0.f)) { return false; }
		Face(Window());
		return true;
	});
	After(TEXT("T a house window is locked from the outside"), 2.0, [this, Window]() { Me()->Interaction->InputPressed(Window()); }, [Window]() { return !Window()->bOpen; });

	// No plot out here: the smuggler's van will not deal, even with ground held.
	auto Van = [this]() { return FindNamed(ALOSmugglerVan::StaticClass(), NAME_None); };
	Step(TEXT("T has a cargo case"), [this]() { PC()->ServerTestGive(TEXT("MedicalCargo"), 1, 0); }, [this]() { return PS()->Inventory.Count(TEXT("MedicalCargo")) == 1; });
	GoTo(TEXT("smuggler's van"), Van);
	After(TEXT("T the van is for residents only"), 2.0, [this]() { Tap(EKeys::E); PC()->ServerSmuggle(FGuid::NewGuid()); }, [this]()
	{
		return PC()->GetPage() == ELOMenuPage::None && PS()->Inventory.Count(TEXT("MedicalCargo")) == 1 && !PC()->bLastSaleOk;
	});
}

// ---------------------------------------------------------------- Raven's Gate security and the fence

void ULOTestDriver::BuildSneak()
{
	auto Target = [this]() { return FindNamed(ALOSupplyTarget::StaticClass(), TEXT("Test1")); };
	// The panel and the camera that watch Freight Cage 7.
	auto Nearest = [this, Target](UClass* Class) -> AActor*
	{
		AActor* Best = nullptr;
		for (TActorIterator<AActor> It(GetWorld(), Class); It && Target(); ++It)
		{
			if (!Best || It->GetDistanceTo(Target()) < Best->GetDistanceTo(Target())) { Best = *It; }
		}
		return Best;
	};
	auto Panel = [Nearest]() { return Cast<ALOAlarmPanel>(Nearest(ALOAlarmPanel::StaticClass())); };
	auto Camera = [Nearest]() { return Cast<ALOSecurityCamera>(Nearest(ALOSecurityCamera::StaticClass())); };

	Step(TEXT("spawned"), []() { ULOUserSettings::Get().InteractMode = ELOInteractMode::Press; ULOUserSettings::Get().InteractKey = EKeys::E; }, [this, Panel, Camera]() { return Me() && Panel() && Camera(); }, 60.0);
	// Sell points move: this server put its Fences on picked sell spots, not the old fixed place.
	Step(TEXT("S the fences stand on picked sell spots"), nullptr, [this]()
	{
		int32 Fences = 0;
		int32 OnSpot = 0;
		for (TActorIterator<ALOFence> It(GetWorld()); It; ++It)
		{
			++Fences;
			for (TActorIterator<ALOSellSpot> Spot(GetWorld()); Spot; ++Spot)
			{
				OnSpot += FVector::Dist2D(Spot->GetActorLocation(), It->GetActorLocation()) < 10.0 ? 1 : 0;
			}
		}
		return Fences == ULOGameSettings::Get().FenceSpots && OnSpot == Fences;
	}, 20.0);
	GoTo(TEXT("alarm panel"), Panel);
	After(TEXT("S no mask, no cutting"), 1.5, [this]() { Tap(EKeys::E); }, [this, Panel]() { return !Me()->Interaction->IsBusy() && !Panel()->bCut; });
	Step(TEXT("masked"), [this]() { Tap(EKeys::M); }, [this]() { return PS()->bMaskOn; });
	Step(TEXT("S camera sees the mask"), [this, Camera]() { const FVector At = Camera()->GetActorLocation() + Camera()->GetActorForwardVector() * 800.f; PC()->ServerTestTeleport(FVector(At.X, At.Y, 110.0)); }, [this]() { return PS()->Heat > 0.f; }, 25.0);
	GoTo(TEXT("alarm panel again"), Panel);
	Step(TEXT("S panel cut"), [this]() { Tap(EKeys::E); }, [Panel]() { return Panel()->bCut; });
	Step(TEXT("S camera shot out"), [this, Camera]() { const FVector At = Camera()->GetActorLocation() + Camera()->GetActorForwardVector() * 800.f; PC()->ServerTestTeleport(FVector(At.X, At.Y, 110.0)); Key(EKeys::LeftMouseButton, true); }, [this, Camera]()
	{
		Face(Camera());
		return Camera()->bBroken;
	}, 25.0);
	Step(TEXT("stopped shooting"), [this]() { Key(EKeys::LeftMouseButton, false); }, []() { return true; });
	GoTo(TEXT("supply target"), Target);
	// Another scenario may have emptied it. It restocks on its own.
	Step(TEXT("supply target is stocked"), []() {}, [Target]() { const ALOSupplyTarget* Supply = Cast<ALOSupplyTarget>(Target()); return Supply && !Supply->bDepleted; }, 200.0);
	Step(TEXT("S quiet raid yields loot"), [this]() { Tap(EKeys::E); }, [this]() { return PS()->Inventory.CountContested() > 0; }, 20.0);
	GoTo(TEXT("fence"), [this]() { return FindNamed(ALOFence::StaticClass(), NAME_None); });
	Step(TEXT("S E opens the fence"), [this]() { Tap(EKeys::E); }, [this]() { return PC()->GetPage() == ELOMenuPage::Fence; });
	auto Pile = [this]() -> ALOCashPile*
	{
		for (TActorIterator<ALOCashPile> It(GetWorld()); It; ++It)
		{
			if (It->SellerName == PS()->GetPlayerName()) { return *It; }
		}
		return nullptr;
	};
	Step(TEXT("S fence buys everything unsecured, paid in cash on the ground"), [this]() { LOTestOut::Money = PS()->Currency; PC()->ServerFence(FGuid::NewGuid()); }, [this, Pile]()
	{
		return PS()->Inventory.CountContested() == 0 && PS()->Currency == LOTestOut::Money && Pile() && Pile()->Amount > 0;
	});
	Step(TEXT("S takes the cash"), [this, Pile]() { LOTestOut::Count = int32(Pile()->Amount); PC()->SetPage(ELOMenuPage::None); Me()->Interaction->InputPressed(Pile()); }, [this, Pile]()
	{
		return !Pile() && PS()->Currency == LOTestOut::Money + LOTestOut::Count;
	}, 15.0);
}
