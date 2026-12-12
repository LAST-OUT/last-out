#include "Test/LOTestDriver.h"

#include "Engine/World.h"
#include "EngineUtils.h"
#include "Game/LOGameMode.h"
#include "Interaction/LOInteraction.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Player/LOCharacter.h"
#include "Player/LOPlayerController.h"
#include "Player/LOPlayerState.h"
#include "Player/LOUserSettings.h"
#include "Profile/LOProfile.h"
#include "World/LORoadblock.h"
#include "World/LOCashPile.h"
#include "Engine/TargetPoint.h"
#include "World/LOSafeArea.h"
#include "World/LOVehicle.h"
#include "World/LOWorldActors.h"

// Process-wide so a scenario continues across travel, which destroys the controller.
namespace LOTest
{
	static int32 StepIndex = 0;
	static bool bEntered = false;
	static double StepStart = 0.0;
	static FString PendingUrl;
	static double LastConnect = 0.0;
	static bool bNewSession = false;
	static bool bDone = false;
	static FGuid FirstInstance;
	static int32 Secured = 0;
	static int64 Currency = 0;
	static FGuid SaleId;
	static TArray<FGuid> SoldItems;
	static int32 Contested = 0;
	static double StepValue = 0.0;
	/** A Loot page opened with something in it (a full bag leaves the rest in the spot). */
	static bool bLootSeen = false;
	static double LootOpenedAt = 0.0;
	static FVector CarAt = FVector::ZeroVector;
}

ULOTestDriver::ULOTestDriver()
{
	PrimaryComponentTick.bCanEverTick = true;
}

ALOPlayerController* ULOTestDriver::PC() const { return Cast<ALOPlayerController>(GetOwner()); }
ALOPlayerState* ULOTestDriver::PS() const { return PC()->GetPlayerState<ALOPlayerState>(); }
ALOCharacter* ULOTestDriver::Me() const { return PC()->GetPawn<ALOCharacter>(); }

AActor* ULOTestDriver::FindNamed(UClass* Class, FName Tag) const
{
	for (TActorIterator<AActor> It(GetWorld(), Class); It; ++It)
	{
		if (Tag.IsNone() || It->ActorHasTag(Tag))
		{
			return *It;
		}
	}
	return nullptr;
}

ALOCharacter* ULOTestDriver::FindRaider() const
{
	for (TActorIterator<ALOCharacter> It(GetWorld()); It; ++It)
	{
		const ALOPlayerState* Other = It->GetPlayerState<ALOPlayerState>();
		if (*It != Me() && !It->IsDead() && Other && Other->PlayerRole == ELOPlayerRole::Raider)
		{
			return *It;
		}
	}
	return nullptr;
}

int32 ULOTestDriver::CountContainers(double Within) const
{
	int32 Count = 0;
	for (TActorIterator<ALOLootContainer> It(GetWorld()); It; ++It)
	{
		// Earlier scenarios on the same server may have left bags elsewhere.
		Count += Within <= 0.0 || (Me() && FVector::Dist(It->GetActorLocation(), Me()->GetActorLocation()) < Within) ? 1 : 0;
	}
	return Count;
}

void ULOTestDriver::Key(const FKey& InKey, bool bDown) const
{
	PC()->InputKey(FInputKeyEventArgs::CreateSimulated(InKey, bDown ? IE_Pressed : IE_Released, bDown ? 1.f : 0.f));
}

void ULOTestDriver::Tap(const FKey& InKey)
{
	Key(InKey, true);
	Releases.Emplace(FPlatformTime::Seconds() + 0.15, InKey);
}

AActor* ULOTestDriver::FindDesk(uint8 Service) const
{
	for (TActorIterator<ALOSafeDesk> It(GetWorld()); It; ++It)
	{
		if (uint8(It->Service) == Service)
		{
			return *It;
		}
	}
	return nullptr;
}

bool ULOTestDriver::InSafeArea() const
{
	const FLOZoneRow& Zone = ULOGameSettings::FindZone(PS()->ZoneId);
	return Me() && !Zone.bAllowPvP && !Zone.bAllowMaskUp;
}

void ULOTestDriver::Face(const AActor* Target) const
{
	FVector Eye;
	FRotator Rotation;
	PC()->GetPlayerViewPoint(Eye, Rotation);
	PC()->SetControlRotation((Target->GetActorLocation() - Eye).Rotation());
}

void ULOTestDriver::Connect(const FString& Url)
{
	LOTest::PendingUrl = Url;
	LOTest::LastConnect = FPlatformTime::Seconds();
	LOTest::bNewSession = false;
	PC()->ConsoleCommand(TEXT("open ") + Url);
}

void ULOTestDriver::Step(const FString& Name, TFunction<void()> Enter, TFunction<bool()> Until, double Timeout)
{
	Steps.Add({ Name, MoveTemp(Enter), MoveTemp(Until), Timeout, 0.0 });
}

void ULOTestDriver::After(const FString& Name, double Seconds, TFunction<void()> Enter, TFunction<bool()> Check)
{
	Steps.Add({ Name, MoveTemp(Enter), MoveTemp(Check), Seconds + 1.0, Seconds });
}

void ULOTestDriver::GoTo(const FString& Name, TFunction<AActor*()> Find, TFunction<bool()> Extra)
{
	Step(TEXT("go to ") + Name, [this, Find]()
	{
		if (const AActor* Target = Find())
		{
			// Every interactable is placed with clear ground on its +X side.
			const FVector Spot = Target->GetActorLocation() + Target->GetActorForwardVector() * 190.f;
			// Containers lie on the floor; everything else is placed by its middle.
			PC()->ServerTestTeleport(Spot + FVector(0, 0, Target->IsA<ALOLootContainer>() ? 110.0 : 60.0));
		}
	}, [this, Find, Extra]()
	{
		const AActor* Target = Find();
		if (!Target || !Me() || !ULOInteractionComponent::IsInRange(Me(), Target, 0.f))
		{
			return false;
		}
		Face(Target);
		return !Extra || Extra();
	});
}

void ULOTestDriver::BeginPlay()
{
	Super::BeginPlay();
	LOTest::bNewSession = true;
	FString Scenario;
	FParse::Value(FCommandLine::Get(), TEXT("LOScenario="), Scenario);
	if (Scenario == TEXT("Raider")) { BuildRaider(); }
	else if (Scenario == TEXT("Bluefor")) { BuildBluefor(); }
	else if (Scenario == TEXT("Disconnect")) { BuildDisconnect(); }
	else if (Scenario == TEXT("Crash")) { BuildCrash(false); }
	else if (Scenario == TEXT("CrashRejoin")) { BuildCrash(true); }
	else if (Scenario == TEXT("Safe")) { BuildSafe(); }
	else if (Scenario == TEXT("Routes")) { BuildRoutes(); }
	else if (Scenario == TEXT("Downtown")) { BuildDowntown(); }
	else if (Scenario == TEXT("Heist")) { BuildHeist(); }
	else if (Scenario == TEXT("Driller")) { BuildVaultGuard(false); }
	else if (Scenario == TEXT("Guard")) { BuildVaultGuard(true); }
	else if (Scenario == TEXT("Runner")) { BuildRoadOut(false); }
	else if (Scenario == TEXT("Checkpoint")) { BuildRoadOut(true); }
	else if (Scenario == TEXT("Coaster")) { BuildRoadOut(false); }
	else if (Scenario == TEXT("Tour")) { BuildTour(); }
	else if (Scenario == TEXT("Shift")) { BuildShift(false); }
	else if (Scenario == TEXT("ShiftMate")) { BuildShift(true); }
	else if (Scenario == TEXT("Cop")) { BuildArrest(false); }
	else if (Scenario == TEXT("Suspect")) { BuildArrest(true); }
	else if (Scenario == TEXT("Sneak")) { BuildSneak(); }
	else if (Scenario == TEXT("Sentry")) { BuildSentry(); }
	else if (Scenario == TEXT("IsleLoot")) { BuildIsleLoot(); }
	else if (Scenario == TEXT("Swim")) { BuildSwim(); }
	else if (Scenario == TEXT("NpcKill")) { BuildNpcKill(); }
	else if (Scenario == TEXT("Settle")) { BuildOutskirts(false); }
	else if (Scenario == TEXT("Burglar")) { BuildOutskirts(true); }
	else if (Scenario == TEXT("Gear")) { BuildGear(); }
	else if (Scenario == TEXT("Driver")) { BuildRoad(true); }
	else if (Scenario == TEXT("Walker")) { BuildRoad(false); }
	if (Steps.IsEmpty())
	{
		UE_LOG(LogLastOut, Error, TEXT("TEST FAIL unknown scenario '%s'"), *Scenario);
		Finish(false);
	}
}

void ULOTestDriver::Finish(bool bOk)
{
	LOTest::bDone = true;
	UE_LOG(LogLastOut, Display, TEXT("TEST DONE %s steps=%d/%d"), bOk ? TEXT("OK") : TEXT("FAILED"), LOTest::StepIndex, Steps.Num());
	FPlatformMisc::RequestExitWithStatus(false, bOk ? 0 : 1);
}

void ULOTestDriver::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* Func)
{
	Super::TickComponent(DeltaTime, TickType, Func);
	const double Now = FPlatformTime::Seconds();
	if (LOTest::bDone)
	{
		return;
	}
	for (int32 Index = Releases.Num() - 1; Index >= 0; --Index)
	{
		if (Now >= Releases[Index].Key)
		{
			Key(Releases[Index].Value, false);
			Releases.RemoveAt(Index);
		}
	}
	// The Loot page opens after every raid and on every dropped bag: take everything, as a player in a hurry would.
	// The page can open before the contents replicate, so give them a moment.
	if (ALOPlayerController* Looter = PC(); Looter && Looter->GetPage() == ELOMenuPage::Loot)
	{
		LOTest::LootOpenedAt = LOTest::LootOpenedAt > 0.0 ? LOTest::LootOpenedAt : Now;
		const ALOInteractableActor* Source = Cast<ALOInteractableActor>(Looter->LootSource.Get());
		const bool bFull = Source && Source->GetLootContents() && !Source->GetLootContents()->Items.IsEmpty();
		if (bFull || Now - LOTest::LootOpenedAt > 3.0)
		{
			if (bFull)
			{
				LOTest::bLootSeen = true;
				Looter->ServerLootAll(Looter->LootSource.Get());
			}
			LOTest::LootOpenedAt = 0.0;
			Looter->LootSource.Reset();
			Looter->SetPage(ELOMenuPage::None);
		}
	}
	const bool bOnline = GetWorld()->GetNetMode() == NM_Client;
	if (!bOnline && !LOTest::PendingUrl.IsEmpty() && Now - LOTest::LastConnect > 8.0)
	{
		UE_LOG(LogLastOut, Display, TEXT("TEST retry connect"));
		Connect(LOTest::PendingUrl); // The previous session may still be closing.
	}

	const FStep& Current = Steps[LOTest::StepIndex];
	if (!LOTest::bEntered)
	{
		if (!bOnline || !PS())
		{
			return;
		}
		LOTest::bEntered = true;
		LOTest::StepStart = Now;
		if (Current.Enter)
		{
			Current.Enter();
		}
		return;
	}
	const double Elapsed = Now - LOTest::StepStart;
	if (Elapsed < Current.SettleSeconds)
	{
		return;
	}
	const bool bOk = bOnline && PS() && Current.Until();
	if (!bOk && Current.SettleSeconds <= 0.0 && Elapsed < Current.Timeout)
	{
		return;
	}
	UE_LOG(LogLastOut, Display, TEXT("TEST %s %02d %s"), bOk ? TEXT("PASS") : TEXT("FAIL"), LOTest::StepIndex + 1, *Current.Name);
	if (!bOk && Me())
	{
		UE_LOG(LogLastOut, Display, TEXT("TEST stuck at %s"), *Me()->GetActorLocation().ToCompactString());
	}
	if (!bOk)
	{
		Finish(false);
		return;
	}
	if (FParse::Param(FCommandLine::Get(), TEXT("LOShots")))
	{
		PC()->ConsoleCommand(TEXT("shot showui"));
	}
	LOTest::bEntered = false;
	if (++LOTest::StepIndex >= Steps.Num())
	{
		Finish(true);
	}
}

// ---------------------------------------------------------------- Raider: milestones 1-6

void ULOTestDriver::BuildRaider()
{
	auto Target1 = [this]() { return FindNamed(ALOSupplyTarget::StaticClass(), TEXT("Test1")); };
	auto Target2 = [this]() { return FindNamed(ALOSupplyTarget::StaticClass(), TEXT("Test2")); };
	auto Exit = [this]() { return FindNamed(ALOExtractionPoint::StaticClass(), NAME_None); };
	auto Market = [this]() { return FindNamed(ALOMarketTerminal::StaticClass(), NAME_None); };
	auto NoLoot = [this]() { return Me() && !Me()->Interaction->IsBusy() && PS()->Inventory.CountContested() == 0; };
	auto Raiding = [this]() { return Me() && Me()->Interaction->GetState().Target != nullptr; };
	auto UseMode = [](ELOInteractMode Mode) { ULOUserSettings::Get().InteractMode = Mode; };
	FString ServerB;
	FParse::Value(FCommandLine::Get(), TEXT("LOServerB="), ServerB);

	Step(TEXT("M1 enters as protected Settler with nothing"), [UseMode]() { UseMode(ELOInteractMode::Press); ULOUserSettings::Get().InteractKey = EKeys::E; }, [this]()
	{
		const ALOGameState* GS = GetWorld()->GetGameState<ALOGameState>();
		LOTest::FirstInstance = GS ? GS->InstanceId : FGuid();
		return Me() && LOTest::FirstInstance.IsValid() && PS()->IsProtectedSettler() && PS()->Inventory.Items.IsEmpty() && PS()->Currency == 0;
	}, 60.0);
	Step(TEXT("M1 can mask up in the Living Core"), [this]() { Tap(EKeys::M); }, [this]() { return PS()->bMaskOn; });
	// Also gives the scripted key time to come back up before it is pressed again.
	After(TEXT("M1 mask stays on"), 0.6, nullptr, [this]() { return PS()->bMaskOn && PS()->PlayerRole == ELOPlayerRole::Raider; });
	Step(TEXT("M1 calm unmask returns to Settler"), [this]() { Tap(EKeys::M); }, [this]() { return !PS()->bMaskOn && PS()->IsProtectedSettler(); });
	GoTo(TEXT("supply target"), Target1);
	After(TEXT("M2 Settler cannot start a raid"), 2.0, [this]() { Tap(EKeys::E); }, [this, NoLoot]() { return NoLoot() && !PS()->bIncidentActive; });
	Step(TEXT("M1 mask replicates Raider role"), [this]() { Tap(EKeys::M); }, [this]() { return PS()->PlayerRole == ELOPlayerRole::Raider && PS()->bMaskOn; });

	// Two clients are needed from here on, so wait for BLUEFOR to be on duty.
	Step(TEXT("M1 sees BLUEFOR role of the other client"), nullptr, [this]()
	{
		for (TActorIterator<ALOPlayerState> It(GetWorld()); It; ++It)
		{
			if (It->PlayerRole == ELOPlayerRole::Bluefor) { return true; }
		}
		return false;
	}, 120.0);

	Step(TEXT("M2 single press of E starts the raid"), [this]() { Tap(EKeys::E); }, Raiding);
	After(TEXT("M2 still running after the key was released"), 1.0, nullptr, Raiding);
	Step(TEXT("M2 second press cancels"), [this]() { Tap(EKeys::E); }, NoLoot);
	After(TEXT("M2 cancelled raid grants no loot"), 8.0, nullptr, NoLoot);

	Step(TEXT("M2 raid started for range test"), [this]() { Tap(EKeys::E); }, Raiding);
	Step(TEXT("M2 leaving range cancels"), [this]() { PC()->ServerTestTeleport(Me()->GetActorLocation() + Me()->GetActorForwardVector() * -900.f); }, NoLoot);
	After(TEXT("M2 range cancel grants no loot"), 7.0, nullptr, NoLoot);
	GoTo(TEXT("supply target again"), Target1);

	Step(TEXT("M2 Hold mode starts on key down"), [this, UseMode]() { UseMode(ELOInteractMode::Hold); Key(EKeys::E, true); }, Raiding);
	Step(TEXT("M2 Hold mode: early release cancels"), [this]() { Key(EKeys::E, false); }, NoLoot);
	After(TEXT("M2 Hold mode early release grants no loot"), 8.0, nullptr, NoLoot);

	Step(TEXT("M2 Press mode raid starts"), [this, UseMode]() { UseMode(ELOInteractMode::Press); Key(EKeys::E, true); }, Raiding);
	After(TEXT("M2 switching to Hold mid-raid does not affect it"), 1.0, [this, UseMode]() { UseMode(ELOInteractMode::Hold); Key(EKeys::E, false); }, Raiding);
	Step(TEXT("M3 completion puts contested loot in the grid"), nullptr, [this]()
	{
		LOTest::Contested = PS()->Inventory.CountContested();
		return LOTest::Contested > 0 && LOTest::Contested == PS()->Inventory.Items.Num();
	}, 12.0);
	After(TEXT("M3 removing the mask keeps Raider role, incident and contested loot"), 1.5, [this, UseMode]() { UseMode(ELOInteractMode::Press); Tap(EKeys::M); }, [this]()
	{
		return !PS()->bMaskOn && PS()->PlayerRole == ELOPlayerRole::Raider && PS()->bIncidentActive && PS()->Inventory.CountContested() == LOTest::Contested;
	});
	Step(TEXT("M4 killed by BLUEFOR, carried inventory gone"), nullptr, [this]() { return Me() && Me()->IsDead() && PS()->Inventory.Items.IsEmpty(); }, 90.0);
	Step(TEXT("M4 respawned as Settler with nothing"), nullptr, [this]() { return Me() && !Me()->IsDead() && PS()->IsProtectedSettler() && PS()->Inventory.Items.IsEmpty(); }, 20.0);

	GoTo(TEXT("second supply target"), Target2);
	Step(TEXT("masked again"), [this]() { Tap(EKeys::M); }, [this]() { return PS()->bMaskOn; });
	Step(TEXT("second raid yields loot"), [this]() { Tap(EKeys::E); }, [this]() { LOTest::Contested = PS()->Inventory.CountContested(); return LOTest::Contested > 0; });
	// Raven's Gate has no extraction truck any more (owner, 2026-12-05): the Raider walks over the fixed East Coast
	// exit line. Maps that still have a truck use it.
	Step(TEXT("go to the extraction point, or onto the exit line"), [this, Exit]()
	{
		if (const AActor* Truck = Exit())
		{
			PC()->ServerTestTeleport(Truck->GetActorLocation() + Truck->GetActorForwardVector() * 190.f + FVector(0, 0, 60));
		}
		else if (const AActor* Line = FindNamed(ALOExitLine::StaticClass(), TEXT("ExitLine_EastCoast")))
		{
			PC()->ServerTestTeleport(Line->GetActorTransform().TransformPositionNoScale(FVector(0, 0, -200)));
		}
	}, [this, Exit]()
	{
		const AActor* Truck = Exit();
		if (!Truck)
		{
			return PS()->bExtracted || !Me();
		}
		if (!Me() || !ULOInteractionComponent::IsInRange(Me(), Truck, 0.f))
		{
			return false;
		}
		Face(Truck);
		return true;
	});
	Step(TEXT("M5 extraction secures every contested item once"), [this, Exit]()
	{
		if (Exit())
		{
			Tap(EKeys::E);
		}
	}, [this]()
	{
		LOTest::Secured = PS()->Inventory.Items.Num();
		return PS()->bExtracted && PS()->Inventory.CountContested() == 0 && PC()->LastSecured == LOTest::Contested && LOTest::Secured == LOTest::Contested && PS()->CompletedExtractions == 1;
	});
	After(TEXT("M5 extracted player has no pawn in the old instance"), 1.0, nullptr, [this]() { return PC()->GetPawn() == nullptr; });

	Step(TEXT("M6 Return as Settler reaches a different instance with goods intact"), [this]() { PC()->ServerReturnAsSettler(); }, [this]()
	{
		const ALOGameState* GS = GetWorld()->GetGameState<ALOGameState>();
		return GS && GS->InstanceId.IsValid() && GS->InstanceId != LOTest::FirstInstance && Me() && PS()->bReturnedAsSettler
			&& PS()->IsProtectedSettler() && PS()->Inventory.Items.Num() == LOTest::Secured && PS()->Inventory.CountContested() == 0;
	}, 60.0);
	After(TEXT("M6 selling away from the market is refused"), 1.5, [this]()
	{
		LOTest::SoldItems.Reset();
		for (const FLOItemInstance& Item : PS()->Inventory.Items) { LOTest::SoldItems.Add(Item.InstanceId); }
		PC()->ServerSell(FGuid::NewGuid(), LOTest::SoldItems);
	}, [this]() { return !PC()->bLastSaleOk && PS()->Currency == 0 && PS()->Inventory.Items.Num() == LOTest::Secured; });
	GoTo(TEXT("market"), Market);
	After(TEXT("M6 selling without a mask is refused"), 1.5, [this]() { PC()->ServerSell(FGuid::NewGuid(), LOTest::SoldItems); }, [this]()
	{
		return !PC()->bLastSaleOk && PS()->Currency == 0 && PS()->Inventory.Items.Num() == LOTest::Secured;
	});
	After(TEXT("M6 market does not open without a mask"), 1.5, [this]() { Tap(EKeys::E); }, [this]() { return PC()->GetPage() == ELOMenuPage::None; });
	Step(TEXT("M6 masks up at the market"), [this]() { Tap(EKeys::M); }, [this]() { return PS()->bMaskOn && !PS()->bIncidentActive; });
	Step(TEXT("M6 E opens the market when masked"), [this]() { Tap(EKeys::E); }, [this]() { return PC()->GetPage() == ELOMenuPage::Market; });
	auto Pile = [this]() -> ALOCashPile*
	{
		for (TActorIterator<ALOCashPile> It(GetWorld()); It; ++It)
		{
			if (It->SellerName == PS()->GetPlayerName()) { return *It; }
		}
		return nullptr;
	};
	Step(TEXT("M6 sells secured goods: the cash lands at their feet"), [this]() { LOTest::SaleId = FGuid::NewGuid(); PC()->ServerSell(LOTest::SaleId, LOTest::SoldItems); }, [this, Pile]()
	{
		return PC()->LastSaleId == LOTest::SaleId && PC()->bLastSaleOk && PC()->LastPayout > 0 && PS()->Currency == 0 && PS()->Inventory.Items.IsEmpty()
			&& Pile() && Pile()->Amount == PC()->LastPayout;
	});
	Step(TEXT("M6 takes the cash"), [this, Pile]() { PC()->SetPage(ELOMenuPage::None); Me()->Interaction->InputPressed(Pile()); }, [this, Pile]()
	{
		LOTest::Currency = PS()->Currency;
		return !Pile() && LOTest::Currency == PC()->LastPayout;
	}, 15.0);
	After(TEXT("M6 retrying the same sale does not pay twice"), 1.5, [this]() { PC()->bLastSaleOk = false; PC()->ServerSell(LOTest::SaleId, LOTest::SoldItems); }, [this, Pile]()
	{
		return PC()->bLastSaleOk && PC()->LastPayout == LOTest::Currency && PS()->Currency == LOTest::Currency && !Pile();
	});
	After(TEXT("M6 selling the same items under a new id is refused"), 1.5, [this]() { PC()->ServerSell(FGuid::NewGuid(), LOTest::SoldItems); }, [this]()
	{
		return !PC()->bLastSaleOk && PS()->Currency == LOTest::Currency;
	});
	Step(TEXT("M6 unmasks after selling"), [this]() { PC()->SetPage(ELOMenuPage::None); Tap(EKeys::M); }, [this]() { return PS()->IsProtectedSettler(); });
	Step(TEXT("M6 dies as a Settler"), [this]() { PC()->ServerTestKill(); }, [this]() { return Me() && Me()->IsDead(); });
	Step(TEXT("M6 proceeds kept after Settler death"), nullptr, [this]() { return Me() && !Me()->IsDead() && PS()->Currency == LOTest::Currency; }, 20.0);
	Step(TEXT("M6 proceeds kept after leaving and rejoining"), [this, ServerB]() { Connect(ServerB + TEXT("?PlayerKey=") + PS()->GetPlayerName()); }, [this]()
	{
		return LOTest::bNewSession && Me() && PS()->Currency == LOTest::Currency && PS()->Inventory.Items.IsEmpty() && PS()->CompletedExtractions == 1;
	}, 90.0);

	auto Board = [this]() { return FindNamed(ALOTravelTerminal::StaticClass(), NAME_None); };
	GoTo(TEXT("travel terminal in Raven's Gate"), Board);
	Step(TEXT("P going back avoids the instance that was robbed"), [this]() { PC()->ServerTravelTo(TEXT("RavensGate")); }, [this]()
	{
		const ALOGameState* GS = GetWorld()->GetGameState<ALOGameState>();
		return GS && GS->InstanceId.IsValid() && GS->InstanceId != LOTest::FirstInstance && Me() && PS()->ZoneId == TEXT("LivingCore") && PS()->Currency == LOTest::Currency;
	}, 60.0);
}

// ---------------------------------------------------------------- BLUEFOR: duty, alert, interception, recovery

void ULOTestDriver::BuildBluefor()
{
	auto Terminal = [this]() { return FindNamed(ALODutyTerminal::StaticClass(), NAME_None); };
	auto Container = [this]() { return FindNamed(ALOLootContainer::StaticClass(), NAME_None); };
	auto Hot = [this]() -> const FLORaidAlert*
	{
		for (const TPair<FGuid, FLORaidAlert>& Pair : PC()->Alerts)
		{
			if (Pair.Value.Type == ELORaidAlertType::LootTaken) { return &Pair.Value; }
		}
		return nullptr;
	};
	// The same alert turns into Tracked once the Raider is hot enough.
	auto Live = [this]() -> const FLORaidAlert*
	{
		for (const TPair<FGuid, FLORaidAlert>& Pair : PC()->Alerts)
		{
			if (Pair.Value.Type == ELORaidAlertType::LootTaken || Pair.Value.Type == ELORaidAlertType::Tracked) { return &Pair.Value; }
		}
		return nullptr;
	};

	Step(TEXT("spawned"), []() { ULOUserSettings::Get().InteractMode = ELOInteractMode::Press; ULOUserSettings::Get().InteractKey = EKeys::E; }, [this]() { return Me() != nullptr; }, 60.0);
	GoTo(TEXT("duty terminal"), Terminal);
	StartDuty(TEXT("M1 duty terminal grants BLUEFOR role and equipment"));
	Step(TEXT("M3 raid alert received with loot taken"), nullptr, [Hot]() { return Hot() != nullptr; }, 180.0);
	After(TEXT("M3 alert stays active"), 4.0, nullptr, [Live]() { return Live() != nullptr; });
	Step(TEXT("intercept: reach the Raider"), [this, Live]()
	{
		const FLORaidAlert* Alert = Live();
		if (!Alert)
		{
			return;
		}
		for (TActorIterator<AActor> It(GetWorld(), ALOSupplyTarget::StaticClass()); It; ++It)
		{
			if (FVector::Dist2D(It->GetActorLocation(), Alert->Location) < 600.0)
			{
				const FVector Spot = It->GetActorLocation() + It->GetActorForwardVector() * 700.f;
				PC()->ServerTestTeleport(FVector(Spot.X, Spot.Y, 110.f));
			}
		}
	}, [this]() { return Me() && FindRaider() && FVector::Dist(FindRaider()->GetActorLocation(), Me()->GetActorLocation()) < 1200.0; });
	After(TEXT("no ground container before the kill"), 0.5, nullptr, [this]() { return CountContainers() == 0; });
	Step(TEXT("M4 BLUEFOR weapon kills the Raider"), [this]() { Key(EKeys::LeftMouseButton, true); }, [this]()
	{
		if (const ALOCharacter* Raider = FindRaider())
		{
			Face(Raider);
			return false;
		}
		return CountContainers() > 0;
	}, 30.0);
	After(TEXT("M4 exactly one container dropped"), 1.0, [this]() { Key(EKeys::LeftMouseButton, false); }, [this]() { return CountContainers() == 1; });
	GoTo(TEXT("container"), Container);
	Step(TEXT("M4 eligible player recovers contested goods"), [this]() { Tap(EKeys::E); }, [this]() { LOTest::Contested = PS()->Inventory.CountContested(); return LOTest::Contested > 0; });
	After(TEXT("M4 container is gone and cannot be looted again"), 2.0, [this]() { Tap(EKeys::E); }, [this]()
	{
		return CountContainers() == 0 && PS()->Inventory.CountContested() == LOTest::Contested;
	});
	GoTo(TEXT("duty terminal"), Terminal);
	Step(TEXT("hands in evidence, salary waits"), [this]() { Tap(EKeys::E); }, [this]() { return PS()->Inventory.CountContested() == 0 && PS()->HasSalary() && PS()->Currency == 0; });
	// Gives the interaction time to finish on this client before E is pressed again.
	After(TEXT("evidence stays logged"), 0.6, nullptr, [this]() { return PS()->HasSalary(); });
	Step(TEXT("ends the shift, equipment returned, salary collected"), [this]() { Tap(EKeys::E); }, [this]()
	{
		return PS()->PlayerRole == ELOPlayerRole::Settler && !PS()->HasSalary() && (PS()->Currency > 0 || !PS()->Inventory.Items.IsEmpty())
			&& !PS()->Inventory.Items.ContainsByPredicate([](const FLOItemInstance& I) { return I.bFactionIssue; });
	});
}

void ULOTestDriver::StartDuty(const FString& Name)
{
	Step(Name, [this]() { Tap(EKeys::E); }, [this]()
	{
		if (PC()->GetPage() == ELOMenuPage::Duty)
		{
			PC()->ServerGoOnDuty(0);
			PC()->SetPage(ELOMenuPage::None);
		}
		return PS()->PlayerRole == ELOPlayerRole::Bluefor && PS()->Inventory.Items.ContainsByPredicate([](const FLOItemInstance& I) { return I.bFactionIssue; });
	});
}

// ---------------------------------------------------------------- Arrest, death on shift, ranks

void ULOTestDriver::BuildArrest(bool bSuspect)
{
	auto Terminal = [this]() { return FindNamed(ALODutyTerminal::StaticClass(), NAME_None); };
	auto Target = [this]() { return FindNamed(ALOSupplyTarget::StaticClass(), TEXT("Test2")); };
	Step(TEXT("spawned"), []() { ULOUserSettings::Get().InteractMode = ELOInteractMode::Press; ULOUserSettings::Get().InteractKey = EKeys::E; }, [this]() { return Me() != nullptr; }, 60.0);
	if (bSuspect)
	{
		Step(TEXT("A carries cash"), [this]() { PC()->ServerTestGive(TEXT("Rations"), 1, 4000); }, [this]() { return PS()->Currency == 4000; });
		GoTo(TEXT("supply target"), Target);
		Step(TEXT("masked"), [this]() { Tap(EKeys::M); }, [this]() { return PS()->bMaskOn; });
		Step(TEXT("raid yields loot"), [this]() { Tap(EKeys::E); }, [this]() { return PS()->Inventory.CountContested() > 0; }, 25.0);
		Step(TEXT("officer has arrived"), nullptr, [this]()
		{
			for (TActorIterator<ALOCharacter> It(GetWorld()); It; ++It)
			{
				const ALOPlayerState* Other = It->GetPlayerState<ALOPlayerState>();
				if (Other && Other->PlayerRole == ELOPlayerRole::Bluefor && FVector::Dist(It->GetActorLocation(), Me()->GetActorLocation()) < 400.0) { return true; }
			}
			return false;
		}, 90.0);
		// The officer tries an arrest before this, and must be refused.
		After(TEXT("A not arrested while standing and armed"), 5.0, nullptr, [this]() { return PS()->Inventory.CountContested() > 0; });
		Step(TEXT("A hands up"), [this]() { Tap(EKeys::G); }, [this]() { return Me() && Me()->bSurrendered; });
		Step(TEXT("A arrested, everything confiscated"), nullptr, [this]() { return PS()->Inventory.Items.IsEmpty() && PS()->PlayerRole == ELOPlayerRole::Settler; }, 40.0);
		Step(TEXT("A a quarter of the cash seized"), nullptr, [this]() { return PS()->Currency == 3000; });
		Step(TEXT("A released as a Settler"), nullptr, [this]() { return Me() && !Me()->IsDead() && PS()->IsProtectedSettler() && !Me()->bSurrendered; }, 20.0);
		return;
	}
	GoTo(TEXT("duty terminal"), Terminal);
	After(TEXT("A ticket refused without scrip"), 1.5, [this]() { PC()->ServerBuyTicket(1); PC()->ServerGoOnDuty(1); }, [this]() { return PS()->IsProtectedSettler() && PS()->RankTickets.IsEmpty(); });
	StartDuty(TEXT("A on duty as Rookie"));
	Step(TEXT("loot taken somewhere"), nullptr, [this]()
	{
		for (const TPair<FGuid, FLORaidAlert>& Pair : PC()->Alerts)
		{
			if (Pair.Value.Type == ELORaidAlertType::LootTaken) { return true; }
		}
		return false;
	}, 120.0);
	GoTo(TEXT("the suspect"), [this]() { return FindNamed(ALOSupplyTarget::StaticClass(), TEXT("Test2")); });
	Step(TEXT("suspect in reach"), nullptr, [this]() { return FindRaider() && ULOInteractionComponent::IsInRange(Me(), FindRaider(), 0.f); });
	After(TEXT("A arrest refused while the suspect is armed"), 1.5, [this]() { Me()->Interaction->InputPressed(FindRaider()); }, [this]() { return !Me()->Interaction->IsBusy() && PS()->PendingSalary == 0; });
	Step(TEXT("suspect surrendered"), nullptr, [this]() { return FindRaider() && FindRaider()->bSurrendered; }, 30.0);
	Step(TEXT("A arrest pays the pool at once"), [this]() { Me()->Interaction->InputPressed(FindRaider()); }, [this]() { return PS()->HasSalary() && PS()->Inventory.CountContested() == 0; });
	After(TEXT("A arrest drops no bag"), 0.6, nullptr, [this]() { return CountContainers() == 0; });
	Step(TEXT("A officer dies"), [this]() { LOTest::Currency = PS()->PendingSalary; LOTest::StepValue = PS()->ShiftEndTime; PC()->ServerTestKill(); }, [this]() { return Me() && Me()->IsDead(); });
	Step(TEXT("A still on the same shift after dying"), nullptr, [this]()
	{
		return Me() && !Me()->IsDead() && PS()->PlayerRole == ELOPlayerRole::Bluefor && PS()->ShiftEndTime == LOTest::StepValue && PS()->PendingSalary == LOTest::Currency
			&& PS()->Inventory.Items.ContainsByPredicate([](const FLOItemInstance& I) { return I.bFactionIssue; });
	}, 20.0);
}

// ---------------------------------------------------------------- Shift: kits, stowed gear, shared pay, timer, map screen

void ULOTestDriver::BuildShift(bool bMate)
{
	auto Rook = [this]() { return FindDesk(uint8(ELODeskService::Kit)); };
	auto Terminal = [this]() { return FindNamed(ALODutyTerminal::StaticClass(), NAME_None); };
	auto Target = [this]() { return FindNamed(ALOSupplyTarget::StaticClass(), TEXT("Test1")); };
	auto Container = [this]() { return FindNamed(ALOLootContainer::StaticClass(), NAME_None); };
	auto OnlyIssue = [this]()
	{
		return PS()->PlayerRole == ELOPlayerRole::Bluefor && !PS()->Inventory.Items.IsEmpty()
			&& !PS()->Inventory.Items.ContainsByPredicate([](const FLOItemInstance& I) { return !I.bFactionIssue; });
	};
	auto HasKit = [this]() { return PS()->Inventory.Items.ContainsByPredicate([](const FLOItemInstance& I) { return I.bStarter && !I.bContested; }); };
	auto OtherOnDuty = [this]()
	{
		for (TActorIterator<ALOPlayerState> It(GetWorld()); It; ++It)
		{
			if (*It != PS() && It->PlayerRole == ELOPlayerRole::Bluefor) { return true; }
		}
		return false;
	};
	FString ServerD;
	FParse::Value(FCommandLine::Get(), TEXT("LOServerD="), ServerD);

	Step(TEXT("spawned"), []() { ULOUserSettings::Get().InteractMode = ELOInteractMode::Press; ULOUserSettings::Get().InteractKey = EKeys::E; }, [this]() { return Me() != nullptr; }, 60.0);
	GoTo(TEXT("Rook"), Rook);
	Step(TEXT("has a kit"), [this]() { PC()->ServerClaimKit(); }, HasKit);
	Step(TEXT("joins the short shift server"), [this, ServerD]() { Connect(ServerD + TEXT("?PlayerKey=") + PS()->GetPlayerName()); }, [this, HasKit]()
	{
		return LOTest::bNewSession && Me() && PS()->ZoneId == TEXT("LivingCore") && HasKit();
	}, 90.0);
	GoTo(TEXT("supply target"), Target);

	if (bMate)
	{
		Step(TEXT("masked"), [this]() { Tap(EKeys::M); }, [this]() { return PS()->bMaskOn; });
		Step(TEXT("raid yields loot"), [this]() { Tap(EKeys::E); }, [this]() { return PS()->Inventory.CountContested() > 0; }, 20.0);
		Step(TEXT("S dies with the kit and the loot"), [this]() { PC()->ServerTestKill(); }, [this]() { return PS()->Inventory.Items.IsEmpty(); });
		Step(TEXT("respawned"), nullptr, [this]() { return Me() && !Me()->IsDead() && PS()->IsProtectedSettler(); }, 20.0);
		GoTo(TEXT("duty terminal"), Terminal);
		StartDuty(TEXT("on duty"));
		Step(TEXT("S gets a share of evidence someone else handed in"), nullptr, [this]() { return PS()->PendingSalary > 0 && PS()->Currency == 0; }, 55.0);
		Step(TEXT("S ending the shift early pays the share"), [this]() { LOTest::Currency = PS()->PendingSalary; Tap(EKeys::E); }, [this]()
		{
			return PS()->PlayerRole == ELOPlayerRole::Settler && PS()->Currency == LOTest::Currency && !PS()->HasSalary();
		});
		return;
	}

	Step(TEXT("container seen"), nullptr, [this]() { return CountContainers() > 0; }, 150.0);
	GoTo(TEXT("container as a Settler"), Container);
	After(TEXT("S a Settler cannot take dropped goods"), 1.5, [this]() { Tap(EKeys::E); }, [this]()
	{
		return PS()->PlayerRole == ELOPlayerRole::Settler && PS()->Inventory.CountContested() == 0 && CountContainers() > 0;
	});
	Step(TEXT("other officer on duty"), nullptr, OtherOnDuty, 60.0);
	GoTo(TEXT("duty terminal"), Terminal);
	StartDuty(TEXT("S on duty without personal gear"));
	Step(TEXT("S carries nothing personal"), nullptr, OnlyIssue);
	GoTo(TEXT("supply target again"), Target);
	GoTo(TEXT("container"), Container);
	Step(TEXT("S recovers loot and the dropped kit"), [this]() { Tap(EKeys::E); }, [this]()
	{
		return PS()->Inventory.Items.ContainsByPredicate([](const FLOItemInstance& I) { return I.bStarter && I.bContested; })
			&& PS()->Inventory.Items.ContainsByPredicate([](const FLOItemInstance& I) { return !I.bStarter && I.bContested; });
	});
	GoTo(TEXT("duty terminal again"), Terminal);
	Step(TEXT("S evidence becomes waiting salary"), [this]() { Tap(EKeys::E); }, [this]() { return PS()->Inventory.CountContested() == 0 && PS()->PendingSalary > 0 && PS()->Currency == 0; });
	Step(TEXT("S warned before the end"), nullptr, [this]()
	{
		return PC()->Messages.ContainsByPredicate([](const TPair<double, FText>& M) { return M.Value.ToString().StartsWith(TEXT("Shift ending soon")); });
	}, 60.0);
	Step(TEXT("S clock at zero opens the map screen"), nullptr, [this]() { return PS()->bShiftOver && !PC()->GetPawn() && PC()->GetPage() == ELOMenuPage::ShiftOver && PS()->PlayerRole == ELOPlayerRole::Settler; }, 60.0);
	Step(TEXT("S map screen cannot be closed"), [this]() { PC()->SetPage(ELOMenuPage::None); }, [this]() { return PC()->GetPage() == ELOMenuPage::ShiftOver; });
	After(TEXT("S home is not open yet"), 1.5, [this]() { PC()->ServerTravelTo(TEXT("Outskirts")); }, [this]() { return PS()->bShiftOver; });
	Step(TEXT("S goes back to a different instance with gear and salary kept"), [this]()
	{
		LOTest::Currency = PS()->PendingSalary;
		LOTest::FirstInstance = GetWorld()->GetGameState<ALOGameState>()->InstanceId;
		PC()->ServerTravelTo(TEXT("RavensGate"));
	}, [this, HasKit]()
	{
		const ALOGameState* GS = GetWorld()->GetGameState<ALOGameState>();
		return GS && GS->InstanceId.IsValid() && GS->InstanceId != LOTest::FirstInstance && Me() && HasKit() && PS()->PendingSalary == LOTest::Currency && PS()->IsProtectedSettler();
	}, 60.0);
	GoTo(TEXT("duty terminal in the new instance"), Terminal);
	After(TEXT("S salary is collected before a new shift"), 1.5, [this]() { Tap(EKeys::E); }, [this]() { return PS()->Currency == LOTest::Currency && !PS()->HasSalary() && PS()->PlayerRole == ELOPlayerRole::Settler; });
	Step(TEXT("S full shift earned a Sergeant ticket"), nullptr, [this]() { return PS()->RankTickets.IsValidIndex(1) && PS()->RankTickets[1] == 1; });
	StartDuty(TEXT("S new shift starts"));
	Step(TEXT("S rejoining mid-shift returns personal gear"), [this]() { Connect(TEXT("127.0.0.1:7778?PlayerKey=") + PS()->GetPlayerName()); }, [this, HasKit]()
	{
		return LOTest::bNewSession && Me() && HasKit() && PS()->IsProtectedSettler() && PS()->Currency == LOTest::Currency;
	}, 90.0);
}

// ---------------------------------------------------------------- Disconnect before extraction

void ULOTestDriver::BuildDisconnect()
{
	auto Target = [this]() { return FindNamed(ALOSupplyTarget::StaticClass(), TEXT("Test3")); };
	FString ServerA;
	FParse::Value(FCommandLine::Get(), TEXT("LOServerA="), ServerA);

	Step(TEXT("spawned"), []() { ULOUserSettings::Get().InteractMode = ELOInteractMode::Press; ULOUserSettings::Get().InteractKey = EKeys::E; }, [this]() { return Me() != nullptr; }, 60.0);
	GoTo(TEXT("supply target"), Target);
	Step(TEXT("masked"), [this]() { Tap(EKeys::M); }, [this]() { return PS()->bMaskOn; });
	Step(TEXT("raid yields contested loot"), [this]() { Tap(EKeys::E); }, [this]() { return PS()->Inventory.CountContested() > 0; });
	Step(TEXT("M5 rejoin after disconnect: nothing secured, role reset"), [this, ServerA]() { Connect(ServerA + TEXT("?PlayerKey=") + PS()->GetPlayerName()); }, [this]()
	{
		return LOTest::bNewSession && Me() && PS()->IsProtectedSettler() && PS()->Inventory.Items.IsEmpty() && PS()->CompletedExtractions == 0 && PS()->Currency == 0;
	}, 90.0);
	GoTo(TEXT("where the loot was left"), Target);
	Step(TEXT("M5 contested loot was left in one container"), nullptr, [this]() { return CountContainers(1000.0) == 1; });
}

// ---------------------------------------------------------------- Routes: every new path is really walked

void ULOTestDriver::WalkTo(const FString& Name, const FVector& Floor)
{
	Step(TEXT("walk to ") + Name, nullptr, [this, Floor]()
	{
		if (!Me())
		{
			return false;
		}
		const FVector Feet = Me()->GetActorLocation() - FVector(0, 0, 90.f);
		const FVector Delta = Floor - Feet;
		if (Delta.Size2D() < 70.0)
		{
			return FMath::Abs(Delta.Z) < 90.0;
		}
		PC()->SetControlRotation(FRotator(0, Delta.Rotation().Yaw, 0));
		Me()->AddMovementInput(Delta.GetSafeNormal2D(), 1.f);
		return false;
	}, 40.0);
}

/** Every road between the two maps, on the servers Tools/PlayLocal.ps1 starts. */
void ULOTestDriver::BuildTour()
{
	Step(TEXT("arrived in the safe area"), []() { ULOUserSettings::Get().InteractMode = ELOInteractMode::Press; }, [this]() { return InSafeArea(); }, 90.0);
	for (const TCHAR* Place : { TEXT("Outskirts"), TEXT("RavensGate"), TEXT("Outskirts"), TEXT("RavensGate") })
	{
		const FName Id(Place);
		GoTo(TEXT("travel terminal"), [this]() { return FindNamed(ALOTravelTerminal::StaticClass(), NAME_None); });
		const FString Map = Id == TEXT("Outskirts") ? TEXT("L_Outskirts") : TEXT("L_RavensGate_Slice");
		Step(FString(TEXT("travelled to ")) + Place, [this, Id]() { PC()->ServerTravelTo(Id); }, [this, Map]() { return Me() && PS() && GetWorld()->GetMapName().Contains(Map); }, 90.0);
	}
}

/** Raven's Gate downtown (Tools/lo_downtown.py): in through the doors and up every stair. */
void ULOTestDriver::BuildDowntown()
{
	Step(TEXT("spawned"), []() {}, [this]() { return Me() != nullptr; }, 60.0);
	auto Visit = [this](const TCHAR* Name, const FVector& Spot)
	{
		Step(FString(TEXT("moved to ")) + Name, [this, Spot]() { PC()->ServerTestTeleport(Spot); }, [this, Spot]() { return Me() && FVector::Dist2D(Me()->GetActorLocation(), Spot) < 120.0; });
	};
	auto Climb = [this](const FString& Name, double X, double Start, double End, double Side, double Z)
	{
		// Walk round the stair opening to the foot of the next flight, then up it.
		WalkTo(Name + TEXT(" walkway"), FVector(Side, End - 50, Z));
		WalkTo(Name + TEXT(" landing"), FVector(Side, Start + 30, Z));
		WalkTo(Name + TEXT(" foot"), FVector(X, Start + 30, Z));
		WalkTo(Name + TEXT(" top"), FVector(X, End - 50, Z + 360));
	};
	// Shops: through the sliding door to the counter
	Visit(TEXT("jeweller"), FVector(-5130, -820, 110));
	WalkTo(TEXT("inside the jeweller"), FVector(-5130, -1100, 10));
	WalkTo(TEXT("jeweller back room"), FVector(-4920, -1800, 10));
	// Motel: reception, upstairs, into a room
	Visit(TEXT("motel"), FVector(-5990, -820, 110));
	WalkTo(TEXT("motel reception"), FVector(-5990, -990, 10));
	WalkTo(TEXT("motel stair foot"), FVector(-5800, -985, 10));
	WalkTo(TEXT("motel upstairs"), FVector(-5800, -1610, 370));
	WalkTo(TEXT("motel corridor"), FVector(-6305, -1625, 370));
	WalkTo(TEXT("motel room"), FVector(-6305, -1300, 370));
	// Corvid Court: hall, three floors
	Visit(TEXT("Corvid Court"), FVector(-6175, -2420, 110));
	WalkTo(TEXT("Corvid Court hall"), FVector(-6240, -2570, 10));
	WalkTo(TEXT("Corvid Court stair foot"), FVector(-6085, -2580, 10));
	WalkTo(TEXT("Corvid Court floor 2"), FVector(-6085, -3200, 370));
	Climb(TEXT("Corvid Court to floor 3"), -6085, -2610, -3150, -6240, 370);
	WalkTo(TEXT("Corvid Court flat"), FVector(-6420, -3280, 730));
	WalkTo(TEXT("inside a flat"), FVector(-6440, -3000, 730));
	// Gatehouse: lobby, stair hall, up four floors, server room
	Visit(TEXT("Gatehouse"), FVector(-3975, -2420, 110));
	WalkTo(TEXT("Gatehouse lobby"), FVector(-3975, -2700, 10));
	WalkTo(TEXT("Gatehouse stair door"), FVector(-3420, -3215, 10));
	WalkTo(TEXT("Gatehouse stair hall"), FVector(-3200, -3215, 10));
	WalkTo(TEXT("Gatehouse hall front"), FVector(-3200, -2580, 10));
	WalkTo(TEXT("Gatehouse stair foot"), FVector(-3060, -2580, 10));
	WalkTo(TEXT("Gatehouse floor 2"), FVector(-3060, -3200, 370));
	Climb(TEXT("Gatehouse to floor 3"), -3060, -2610, -3150, -3200, 370);
	Climb(TEXT("Gatehouse to floor 4"), -3060, -2610, -3150, -3200, 730);
	WalkTo(TEXT("Gatehouse top hall"), FVector(-3200, -3215, 1090));
	WalkTo(TEXT("Gatehouse top floor"), FVector(-3450, -3215, 1090));
	WalkTo(TEXT("outside the server room"), FVector(-4550, -3400, 1090));
	WalkTo(TEXT("server room"), FVector(-4550, -3800, 1090));
	// Gate Market
	Visit(TEXT("Gate Market"), FVector(-6125, 700, 110));
	WalkTo(TEXT("inside the market"), FVector(-6125, 1750, 10));
	WalkTo(TEXT("back of the market"), FVector(-6125, 2500, 10));
	// Ashford Savings in the Gatehouse lobby: open an account, withdraw at the ATM
	Step(TEXT("B has cash"), [this]() { PC()->ServerTestGive(TEXT("Rations"), 1, 6000); }, [this]() { return PS()->Currency >= 6000; });
	Visit(TEXT("Ashford Savings"), FVector(-4700, -3200, 110));
	GoTo(TEXT("bank counter"), [this]() { return FindNamed(ALOMoneyTerminal::StaticClass(), TEXT("BankCounter")); });
	Step(TEXT("B E opens the bank counter"), [this]() { ULOUserSettings::Get().InteractMode = ELOInteractMode::Press; ULOUserSettings::Get().InteractKey = EKeys::E; Tap(EKeys::E); },
		[this]() { return PC()->GetPage() == ELOMenuPage::Money && PC()->MoneyPlace == ELOMoneyPlace::Bank; });
	Step(TEXT("B opens an account"), [this]() { LOTest::Currency = PS()->Currency; PC()->ServerMoney(uint8(ELOMoneyAction::OpenAccount), 0); }, [this]()
	{
		return PS()->bBankAccount && PS()->Currency == LOTest::Currency - LOMoney::AccountPrice;
	});
	After(TEXT("B empty account pays nothing"), 1.5, [this]() { PC()->ServerMoney(uint8(ELOMoneyAction::Withdraw), 500); }, [this]() { return PS()->Bank == 0 && PS()->Currency == LOTest::Currency - LOMoney::AccountPrice; });
	Step(TEXT("bank closed"), [this]() { PC()->SetPage(ELOMenuPage::None); }, [this]() { return PC()->GetPage() == ELOMenuPage::None; });
	GoTo(TEXT("lobby ATM"), [this]() { return FindNamed(ALOMoneyTerminal::StaticClass(), TEXT("LobbyAtm")); });
	Step(TEXT("B E opens the ATM"), [this]() { Tap(EKeys::E); }, [this]() { return PC()->GetPage() == ELOMenuPage::Money && PC()->MoneyPlace == ELOMoneyPlace::Atm; });
}

void ULOTestDriver::BuildRoutes()
{
	auto Named = [this](const TCHAR* Tag) { const FName Name(Tag); return [this, Name]() { return FindNamed(ALOSupplyTarget::StaticClass(), Name); }; };
	auto Medic = [this]() { return FindNamed(ALOMedicalPost::StaticClass(), NAME_None); };
	Step(TEXT("spawned"), []() { ULOUserSettings::Get().InteractMode = ELOInteractMode::Press; ULOUserSettings::Get().InteractKey = EKeys::E; }, [this]() { return Me() != nullptr; }, 60.0);

	GoTo(TEXT("medical post"), Medic);
	After(TEXT("G medic refuses a healthy player"), 4.0, [this]() { Tap(EKeys::E); }, [this]() { return Me() && Me()->Health == ALOCharacter::MaxHealth && !Me()->Interaction->IsBusy(); });
	Step(TEXT("G hurt"), [this]() { PC()->ServerTestHurt(); }, [this]() { return Me()->Health < ALOCharacter::MaxHealth; });
	Step(TEXT("G medic heals"), [this]() { Tap(EKeys::E); }, [this]() { return Me()->Health == ALOCharacter::MaxHealth; });

	Step(TEXT("moved to the freight ramp"), [this]() { PC()->ServerTestTeleport(FVector(1900, -3850, 110)); }, [this]() { return Me()->GetActorLocation().X > 1800.0; });
	WalkTo(TEXT("freight ramp top"), FVector(2150, -3850, 0));
	WalkTo(TEXT("freight ramp bottom"), FVector(3700, -3850, -600));
	WalkTo(TEXT("tunnel crossing"), FVector(5500, -3850, -600));
	WalkTo(TEXT("bunker"), FVector(5500, -300, -600));
	Step(TEXT("G zone is the Underworks"), nullptr, [this]() { return PS()->ZoneId == TEXT("Underworks"); });
	GoTo(TEXT("bunker cache"), Named(TEXT("Bunker")));
	Step(TEXT("masked"), [this]() { Tap(EKeys::M); }, [this]() { return PS()->bMaskOn; });
	Step(TEXT("G bunker cache yields contested loot"), [this]() { Tap(EKeys::E); }, [this]() { return PS()->Inventory.CountContested() > 0; }, 25.0);
	Step(TEXT("K raids are counted for the Operation Board"), nullptr, [this]() { return LOBoard::Feat(PS()->Feats, LOBoard::Raids) >= 1; });
	// Key rooms off the tunnel: the green key opens the storeroom and stays in the lock.
	auto GreenDoor = [this]() { return Cast<ALOKeyDoor>(FindNamed(ALOKeyDoor::StaticClass(), TEXT("KeyDoor_Storeroom"))); };
	WalkTo(TEXT("key room corridor"), FVector(5500, -1200, -600));
	GoTo(TEXT("storeroom door"), GreenDoor);
	After(TEXT("K locked without a key"), 1.5, [this]() { Tap(EKeys::E); }, [GreenDoor]() { return GreenDoor() && !GreenDoor()->bDepleted; });
	Step(TEXT("K carries a green key"), [this]() { PC()->ServerTestGive(TEXT("KeyGreen"), 1, 0); }, [this]() { return PS()->Inventory.Count(TEXT("KeyGreen")) == 1; });
	Step(TEXT("K the green key opens the storeroom"), [this]() { LOTest::Currency = LOBoard::Feat(PS()->Feats, LOBoard::KeyRooms); Tap(EKeys::E); }, [this, GreenDoor]()
	{
		return GreenDoor()->bDepleted && PS()->Inventory.Count(TEXT("KeyGreen")) == 0 && LOBoard::Feat(PS()->Feats, LOBoard::KeyRooms) == LOTest::Currency + 1;
	}, 20.0);
	GoTo(TEXT("storeroom shelves"), Named(TEXT("UW_StoreRack")));
	// Loot spots now roll extra valuables; with a full bag the rest stays in the spot. A Loot page with goods in it counts too.
	Step(TEXT("K storeroom shelves yield loot"), [this]() { LOTest::Contested = PS()->Inventory.CountContested(); LOTest::bLootSeen = false; Tap(EKeys::E); }, [this]() { return PS()->Inventory.CountContested() > LOTest::Contested || LOTest::bLootSeen; }, 25.0);
	WalkTo(TEXT("back in the tunnel"), FVector(5500, -1200, -600));
	WalkTo(TEXT("bunker middle"), FVector(5500, 0, -600));
	WalkTo(TEXT("north tunnel end"), FVector(5500, 3850, -600));
	WalkTo(TEXT("rail ramp top"), FVector(3800, 3850, 0));
	WalkTo(TEXT("rail yard edge"), FVector(3750, 2950, 0));
	WalkTo(TEXT("Spire foot"), FVector(6000, 2800, 0));
	WalkTo(TEXT("Spire landing 1"), FVector(7400, 2800, 300));
	WalkTo(TEXT("Spire landing 2"), FVector(7400, 4200, 600));
	WalkTo(TEXT("Spire landing 3"), FVector(6000, 4200, 900));
	WalkTo(TEXT("Spire landing 4"), FVector(6000, 2800, 1200));
	WalkTo(TEXT("Spire bridge"), FVector(6300, 2820, 1200));
	WalkTo(TEXT("Spire deck"), FVector(6300, 3100, 1200));
	Step(TEXT("G zone is the Spire"), nullptr, [this]() { return PS()->ZoneId == TEXT("Spire"); });
	Step(TEXT("G still contested up here"), nullptr, [this]() { return PS()->bIncidentActive && PS()->Inventory.CountContested() > 0; });
	GoTo(TEXT("signal room"), Named(TEXT("Signal")));
	Step(TEXT("G signal room yields more loot"), [this]() { LOTest::Contested = PS()->Inventory.CountContested(); LOTest::bLootSeen = false; Tap(EKeys::E); }, [this]() { return PS()->Inventory.CountContested() > LOTest::Contested || LOTest::bLootSeen; }, 25.0);

	Step(TEXT("moved to the east ramp"), [this]() { PC()->ServerTestTeleport(FVector(9100, -3850, 110)); }, [this]() { return Me()->GetActorLocation().X > 9000.0; });
	WalkTo(TEXT("east ramp top"), FVector(8850, -3850, 0));
	WalkTo(TEXT("east ramp bottom"), FVector(7300, -3850, -600));
	WalkTo(TEXT("back up the east ramp"), FVector(8900, -3850, 0));
	WalkTo(TEXT("Outer Reach post"), FVector(9100, -3000, 0));
	WalkTo(TEXT("between the rubble and Post 4"), FVector(8250, -3000, 0));
	WalkTo(TEXT("east of Post 4"), FVector(8250, -560, 0));
	WalkTo(TEXT("round the Post 4 wall"), FVector(7850, -560, 0));
	WalkTo(TEXT("Post 4"), FVector(7650, -850, 0));
	GoTo(TEXT("Post 4 supplies"), Named(TEXT("Post")));
	Step(TEXT("G Post 4 yields more loot"), [this]() { LOTest::Contested = PS()->Inventory.CountContested(); LOTest::bLootSeen = false; Tap(EKeys::E); }, [this]() { return PS()->Inventory.CountContested() > LOTest::Contested || LOTest::bLootSeen; }, 25.0);

	Step(TEXT("moved to the power station"), [this]() { PC()->ServerTestTeleport(FVector(-1850, 2700, 110)); }, [this]() { return Me()->GetActorLocation().X < -1700.0; });
	WalkTo(TEXT("Grid Store gap"), FVector(-1900, 2975, 0));
	WalkTo(TEXT("inside the Grid Store yard"), FVector(-2280, 2990, 0));

	// The seafront: coast road, beach steps and the whole pier
	Step(TEXT("moved to the coast road"), [this]() { PC()->ServerTestTeleport(FVector(-8150, -1500, 110)); }, [this]() { return Me()->GetActorLocation().X < -8000.0; });
	WalkTo(TEXT("pier start"), FVector(-9100, -1500, 26));
	WalkTo(TEXT("pier middle"), FVector(-11000, -1500, 26));
	WalkTo(TEXT("pier end"), FVector(-13000, -1500, 26));
	Step(TEXT("moved to the promenade"), [this]() { PC()->ServerTestTeleport(FVector(-8650, 0, 120)); }, [this]() { return Me()->GetActorLocation().X > -8900.0; });
	WalkTo(TEXT("beach"), FVector(-9400, 0, -20));
	WalkTo(TEXT("water edge"), FVector(-10000, 0, -95));
	WalkTo(TEXT("back on the promenade"), FVector(-8650, 0, 14));
	GoTo(TEXT("Grid Store supplies"), Named(TEXT("Grid")));
	Step(TEXT("G Grid Store yields more loot"), [this]() { LOTest::Contested = PS()->Inventory.CountContested(); LOTest::bLootSeen = false; Tap(EKeys::E); }, [this]() { return PS()->Inventory.CountContested() > LOTest::Contested || LOTest::bLootSeen; }, 25.0);
}

/** The Harbour Exchange: glass case, shut vault, drilled door, gold, and back out on foot. */
void ULOTestDriver::BuildHeist()
{
	auto Named = [this](const TCHAR* Tag) { const FName Name(Tag); return [this, Name]() { return FindNamed(ALOSupplyTarget::StaticClass(), Name); }; };
	auto Door = [this]() { return Cast<ALOSupplyTarget>(FindNamed(ALOSupplyTarget::StaticClass(), TEXT("Vault"))); };
	auto Gold = [this]() { return Cast<ALOSupplyTarget>(FindNamed(ALOSupplyTarget::StaticClass(), TEXT("Gold"))); };
	Step(TEXT("spawned"), []() { ULOUserSettings::Get().InteractMode = ELOInteractMode::Press; ULOUserSettings::Get().InteractKey = EKeys::E; }, [this]() { return Me() != nullptr; }, 60.0);
	Step(TEXT("carries a Yard Drill"), [this]() { PC()->ServerTestGive(TEXT("Drill"), 1, 0); }, [this]() { return PS()->Inventory.Count(TEXT("Drill")) > 0; });
	Step(TEXT("moved outside the Exchange"), [this]() { PC()->ServerTestTeleport(FVector(-8100, 3400, 120)); }, [this]() { return Me()->GetActorLocation().X < -8000.0; });
	WalkTo(TEXT("banking hall"), FVector(-7300, 3400, 11));
	Step(TEXT("masked"), [this]() { Tap(EKeys::M); }, [this]() { return PS()->bMaskOn; });
	GoTo(TEXT("glass case"), Named(TEXT("Case")));
	Step(TEXT("H case yields jewellery"), [this]() { Tap(EKeys::E); }, [this]() { return PS()->Inventory.Count(TEXT("Jewellery")) > 0; }, 25.0);
	Step(TEXT("H gold is locked behind the door"), nullptr, [this, Gold, Door]()
	{
		FText Reason;
		return Gold() && Door() && Gold()->LockedBy == Door() && !Door()->bDepleted && !Gold()->CanInteract(Me(), Reason);
	});
	// Wait until the case is finished on this side too, or the next press only cancels it.
	GoTo(TEXT("vault door"), Named(TEXT("Vault")), [this]() { return !Me()->Interaction->IsBusy(); });
	Step(TEXT("H drill placed, the city alarm rings"), [this]() { Tap(EKeys::E); }, [Door]() { const ALOVaultDoor* Vault = Cast<ALOVaultDoor>(Door()); return Vault && Vault->IsDrilling(); }, 20.0);
	After(TEXT("H the drill runs on its own"), 1.0, nullptr, [this, Door]()
	{
		FText Reason;
		const ALOVaultDoor* Vault = Cast<ALOVaultDoor>(Door());
		return Vault && Vault->IsDrilling() && !Vault->CanInteract(Me(), Reason) && Vault->DrillSecondsLeft() > 1.f && !Door()->bDepleted;
	});
	Step(TEXT("H vault door drilled open"), nullptr, [Door]() { return Door()->bDepleted; }, 90.0);
	WalkTo(TEXT("in front of the vault"), FVector(-7130, 3740, 11));
	WalkTo(TEXT("inside the vault"), FVector(-7130, 4080, 11));
	GoTo(TEXT("gold rack"), Named(TEXT("Gold")));
	Step(TEXT("H gold rack yields bars"), [this]() { Tap(EKeys::E); }, [this]() { return PS()->Inventory.Count(TEXT("GoldBar")) > 0; }, 25.0);
	Step(TEXT("H everything is contested"), nullptr, [this]() { return PS()->bIncidentActive && PS()->Inventory.CountContested() >= 2; });
	WalkTo(TEXT("vault middle"), FVector(-7130, 4080, 11));
	WalkTo(TEXT("out of the vault"), FVector(-7130, 3700, 11));
	WalkTo(TEXT("hall"), FVector(-7200, 3400, 11));
	WalkTo(TEXT("coast road"), FVector(-8100, 3400, 5));
}

/** Two players at the Exchange vault: a raider places the drill, an officer on duty takes it off before it finishes. */
void ULOTestDriver::BuildVaultGuard(bool bGuard)
{
	auto Vault = [this]() { return Cast<ALOVaultDoor>(FindNamed(ALOSupplyTarget::StaticClass(), TEXT("Vault"))); };
	auto Drilling = [Vault]() { return Vault() && Vault()->IsDrilling(); };
	Step(TEXT("spawned"), []() { ULOUserSettings::Get().InteractMode = ELOInteractMode::Press; ULOUserSettings::Get().InteractKey = EKeys::E; }, [this]() { return Me() != nullptr; }, 60.0);
	if (bGuard)
	{
		GoTo(TEXT("duty terminal"), [this]() { return FindNamed(ALODutyTerminal::StaticClass(), NAME_None); });
		StartDuty(TEXT("V on duty"));
		Step(TEXT("moved outside the Exchange"), [this]() { PC()->ServerTestTeleport(FVector(-8100, 3400, 120)); }, [this]() { return Me()->GetActorLocation().X < -8000.0; });
		WalkTo(TEXT("banking hall"), FVector(-7300, 3400, 11));
		Step(TEXT("V hears the vault alarm"), nullptr, Drilling, 150.0);
		GoTo(TEXT("vault door"), Vault);
		Step(TEXT("V may take the drill off"), nullptr, [this, Vault]() { FText Reason; return Vault() && Vault()->IsDrilling() && Vault()->CanInteract(Me(), Reason); });
		Step(TEXT("V drill taken off before it finished"), [this]() { Tap(EKeys::E); }, [Vault]() { return Vault() && !Vault()->IsDrilling() && !Vault()->bDepleted; }, 20.0);
		// Leave the room so the raider sees the shut door with nobody in the way.
		WalkTo(TEXT("back to the hall"), FVector(-7300, 3400, 11));
		return;
	}
	Step(TEXT("carries a Yard Drill"), [this]() { PC()->ServerTestGive(TEXT("Drill"), 1, 0); }, [this]() { return PS()->Inventory.Count(TEXT("Drill")) > 0; });
	Step(TEXT("moved outside the Exchange"), [this]() { PC()->ServerTestTeleport(FVector(-8300, 3400, 120)); }, [this]() { return Me()->GetActorLocation().X < -8000.0; });
	WalkTo(TEXT("banking hall"), FVector(-7300, 3400, 11));
	WalkTo(TEXT("hall, east side"), FVector(-7250, 3550, 11));
	Step(TEXT("an officer is in the hall"), nullptr, [this]()
	{
		for (TActorIterator<ALOCharacter> It(GetWorld()); It; ++It)
		{
			const ALOPlayerState* Other = It->GetPlayerState<ALOPlayerState>();
			if (*It != Me() && Other && Other->PlayerRole == ELOPlayerRole::Bluefor && FVector::Dist2D(It->GetActorLocation(), Me()->GetActorLocation()) < 1200.0) { return true; }
		}
		return false;
	}, 150.0);
	Step(TEXT("masked"), [this]() { Tap(EKeys::M); }, [this]() { return PS()->bMaskOn; });
	GoTo(TEXT("vault door"), Vault);
	Step(TEXT("V drill placed"), [this]() { Tap(EKeys::E); }, Drilling, 20.0);
	WalkTo(TEXT("out of the officer's way"), FVector(-7250, 3550, 11));
	Step(TEXT("V the officer pulled the drill"), nullptr, [Vault]() { return Vault() && !Vault()->IsDrilling() && !Vault()->bDepleted; }, 60.0);
	After(TEXT("V the door stays shut"), 3.0, nullptr, [Vault]() { return Vault() && !Vault()->bDepleted && !Vault()->IsDrilling(); });
}

/** The road out east. Runner: a Raider with loot drives over the state line and is extracted.
 *  Checkpoint: an officer sets a spike strip and a barrier on the highway, drives into them, and packs the barrier away. */
void ULOTestDriver::BuildRoadOut(bool bOfficer)
{
	// The newest car: the one this player owns nearest where the last one was asked for.
	auto MyVehicle = [this]() -> ALOVehicle*
	{
		ALOVehicle* Best = nullptr;
		for (TActorIterator<ALOVehicle> It(GetWorld()); It; ++It)
		{
			if (It->OwnerName == PS()->GetPlayerName() && (!Best || FVector::DistSquared2D(It->GetActorLocation(), LOTest::CarAt) < FVector::DistSquared2D(Best->GetActorLocation(), LOTest::CarAt)))
			{
				Best = *It;
			}
		}
		return Best;
	};
	auto Block = [this](bool bSpikes) -> ALORoadblock*
	{
		for (TActorIterator<ALORoadblock> It(GetWorld()); It; ++It)
		{
			if (It->bSpikes == bSpikes) { return *It; }
		}
		return nullptr;
	};
	auto Use = [this](const TCHAR* Item)
	{
		const FName Id(Item);
		if (const FLOItemInstance* Found = PS()->Inventory.Items.FindByPredicate([Id](const FLOItemInstance& I) { return I.ItemId == Id; }))
		{
			PC()->ServerUseItem(Found->InstanceId);
		}
	};
	auto Board = [this, MyVehicle](const FVector& At, float Yaw = 0.f)
	{
		Step(TEXT("a car on the road"), [this, At, Yaw]() { LOTest::CarAt = At; PC()->ServerTestVehicle(TEXT("Runner"), At, Yaw); }, [MyVehicle, At]()
		{
			return MyVehicle() && FVector::Dist2D(MyVehicle()->GetActorLocation(), At) < 300.0;
		});
		Step(TEXT("beside it"), [this, MyVehicle]() { PC()->ServerTestTeleport(MyVehicle()->GetActorTransform().TransformPositionNoScale(FVector(0, 190, 60))); }, [this, MyVehicle]()
		{
			if (!Me() || !MyVehicle() || !ULOInteractionComponent::IsInRange(Me(), MyVehicle(), 0.f)) { return false; }
			Face(MyVehicle());
			return true;
		});
		Step(TEXT("gets in"), [this, MyVehicle]() { Me()->Interaction->InputPressed(MyVehicle()); }, [this, MyVehicle]() { return Me()->Vehicle && Me()->Vehicle == MyVehicle(); });
	};
	// The exits sit on the islands' outer coast (lo_hubs): a car 15 m inland of the named line, facing out over it.
	auto BoardLine = [this, MyVehicle](FName Line)
	{
		Step(TEXT("a car before the state line"), [this, Line]()
		{
			const AActor* Found = FindNamed(ALOExitLine::StaticClass(), Line);
			const FTransform T = Found ? Found->GetActorTransform() : FTransform::Identity;
			LOTest::CarAt = T.TransformPositionNoScale(FVector(-1500, 0, -180));
			PC()->ServerTestVehicle(TEXT("Runner"), LOTest::CarAt, T.Rotator().Yaw);
		}, [this, MyVehicle, Line]()
		{
			return FindNamed(ALOExitLine::StaticClass(), Line) && MyVehicle() && FVector::Dist2D(MyVehicle()->GetActorLocation(), LOTest::CarAt) < 300.0;
		});
		Step(TEXT("beside it"), [this, MyVehicle]() { PC()->ServerTestTeleport(MyVehicle()->GetActorTransform().TransformPositionNoScale(FVector(0, 190, 60))); }, [this, MyVehicle]()
		{
			if (!Me() || !MyVehicle() || !ULOInteractionComponent::IsInRange(Me(), MyVehicle(), 0.f)) { return false; }
			Face(MyVehicle());
			return true;
		});
		Step(TEXT("gets in"), [this, MyVehicle]() { Me()->Interaction->InputPressed(MyVehicle()); }, [this, MyVehicle]() { return Me()->Vehicle && Me()->Vehicle == MyVehicle(); });
	};
	auto Over = [this](FName Line)
	{
		const AActor* Found = FindNamed(ALOExitLine::StaticClass(), Line);
		return Found && Me() && FVector::Dist2D(Found->GetActorLocation(), Me()->GetActorLocation()) < 2500.0;
	};
	Step(TEXT("spawned"), []() { ULOUserSettings::Get().InteractMode = ELOInteractMode::Press; ULOUserSettings::Get().InteractKey = EKeys::E; }, [this]() { return Me() != nullptr; }, 60.0);
	FString Scenario;
	FParse::Value(FCommandLine::Get(), TEXT("LOScenario="), Scenario);
	// Someone else's sale payout on the ground: Raiders grab it, officers seize it, Settlers leave it.
	const FString Stranger = TEXT("stranger_") + Scenario;
	auto Pile = [this, Stranger]() -> ALOCashPile*
	{
		for (TActorIterator<ALOCashPile> It(GetWorld()); It; ++It)
		{
			if (It->SellerName == Stranger) { return *It; }
		}
		return nullptr;
	};
	auto StrangersCash = [this, Pile, Stranger](const FString& Name, bool bTaken, int64 Gain)
	{
		Step(TEXT("someone else's cash on the ground"), [this, Stranger]() { PC()->ServerTestCash(600, Stranger); }, [Pile]() { return Pile() != nullptr; });
		After(Name, bTaken ? 4.5 : 5.0, [this, Pile]() { LOTest::Currency = PS()->Currency; LOTest::StepValue = PS()->Heat; Me()->Interaction->InputPressed(Pile()); }, [this, Pile, bTaken, Gain]()
		{
			return (Pile() == nullptr) == bTaken && PS()->Currency == LOTest::Currency + Gain && (Gain == 0 || PS()->Heat > LOTest::StepValue);
		});
	};
	if (Scenario == TEXT("Coaster"))
	{
		StrangersCash(TEXT("K a Settler cannot take someone else's cash"), false, 0);
		// The two fixed exits (West Gate, East Coast): a Settler crossing either gets the travel map.
		BoardLine(TEXT("ExitLine_WestGate"));
		Step(TEXT("K drives west out of the West Gate"), [this]() { Key(EKeys::W, true); }, [this, Over]() { return PC()->GetPage() == ELOMenuPage::Travel && Over(TEXT("ExitLine_WestGate")); }, 40.0);
		Step(TEXT("stops"), [this]() { Key(EKeys::W, false); PC()->SetPage(ELOMenuPage::None); }, [this]() { return Me()->Vehicle && FMath::Abs(Me()->Vehicle->GetSpeed()) < 60.f && PC()->GetPage() == ELOMenuPage::None; }, 20.0);
		Step(TEXT("gets out"), [this]() { Tap(EKeys::E); }, [this]() { return !Me()->Vehicle; });
		BoardLine(TEXT("ExitLine_EastCoast"));
		Step(TEXT("K drives east out of the East Coast exit"), [this]() { Key(EKeys::W, true); }, [this, Over]() { return PC()->GetPage() == ELOMenuPage::Travel && Over(TEXT("ExitLine_EastCoast")); }, 40.0);
		Step(TEXT("K stops before the end of the road"), [this]() { Key(EKeys::W, false); }, [this]() { return Me()->Vehicle && FMath::Abs(Me()->Vehicle->GetSpeed()) < 60.f; }, 20.0);
		return;
	}
	if (!bOfficer)
	{
		// Any cage still full: Raider shares the server and may have emptied Test1 first.
		GoTo(TEXT("freight cage"), [this]() -> AActor*
		{
			for (const TCHAR* Name : { TEXT("Test1"), TEXT("Test3"), TEXT("Test2") })
			{
				if (ALOSupplyTarget* Cage = Cast<ALOSupplyTarget>(FindNamed(ALOSupplyTarget::StaticClass(), Name)); Cage && !Cage->bDepleted) { return Cage; }
			}
			return FindNamed(ALOSupplyTarget::StaticClass(), TEXT("Test1"));
		});
		Step(TEXT("masked"), [this]() { Tap(EKeys::M); }, [this]() { return PS()->bMaskOn; });
		Step(TEXT("X raid yields loot"), [this]() { Tap(EKeys::E); }, [this]() { return PS()->Inventory.CountContested() > 0 && PS()->PlayerRole == ELOPlayerRole::Raider; }, 25.0);
		StrangersCash(TEXT("X a Raider grabs someone else's cash, and gets hotter"), true, 600);
		BoardLine(TEXT("ExitLine_EastCoast"));
		Step(TEXT("X drives over the state line and is extracted"), [this]() { Key(EKeys::W, true); }, [this]() { return PS()->bExtracted && PC()->GetPage() == ELOMenuPage::Extracted; }, 40.0);
		Step(TEXT("X loot secured"), [this]() { Key(EKeys::W, false); }, [this]() { return PS()->Inventory.CountContested() == 0 && PS()->CompletedExtractions >= 1 && PS()->PlayerRole == ELOPlayerRole::Settler; }, 15.0);
		return;
	}
	GoTo(TEXT("duty terminal"), [this]() { return FindNamed(ALODutyTerminal::StaticClass(), NAME_None); });
	StartDuty(TEXT("C on duty"));
	Step(TEXT("C carries the checkpoint kit"), nullptr, [this]() { return PS()->Inventory.Count(TEXT("Roadblock")) == 2 && PS()->Inventory.Count(TEXT("SpikeStrip")) == 1; });
	StrangersCash(TEXT("C an officer seizes cash as evidence"), true, 0);
	auto FaceEast = [this](const FString& Name, const FVector& At)
	{
		Step(Name, [this, At]() { PC()->ServerTestTeleport(At); PC()->SetControlRotation(FRotator::ZeroRotator); }, [this, At]()
		{
			PC()->SetControlRotation(FRotator::ZeroRotator);
			return Me() && FVector::Dist2D(Me()->GetActorLocation(), At) < 150.0 && FMath::Abs(FRotator::NormalizeAxis(Me()->GetActorRotation().Yaw)) < 5.0;
		});
	};
	FaceEast(TEXT("on the highway"), FVector(12600, 330, 110));
	Step(TEXT("C barrier set across the road"), [Use]() { Use(TEXT("Roadblock")); }, [this, Block]() { return Block(false) && Block(false)->GetActorLocation().X > 12700.0 && PS()->Inventory.Count(TEXT("Roadblock")) == 1; });
	FaceEast(TEXT("further back"), FVector(11600, 330, 110));
	Step(TEXT("C spike strip laid"), [Use]() { Use(TEXT("SpikeStrip")); }, [this, Block]() { return Block(true) && PS()->Inventory.Count(TEXT("SpikeStrip")) == 0; });
	Board(FVector(10900, 330, 120));
	Step(TEXT("C spikes shred the tyres"), [this]() { Key(EKeys::W, true); }, [this]() { return Me()->Vehicle && Me()->Vehicle->IsFlat(); }, 20.0);
	After(TEXT("C the barrier holds the car"), 8.0, nullptr, [this, Block]() { return Block(false) && Me()->Vehicle && Me()->Vehicle->GetActorLocation().X < Block(false)->GetActorLocation().X - 100.0; });
	Step(TEXT("stops"), [this]() { Key(EKeys::W, false); }, [this]() { return Me()->Vehicle && FMath::Abs(Me()->Vehicle->GetSpeed()) < 60.f; }, 20.0);
	Step(TEXT("gets out"), [this]() { Tap(EKeys::E); }, [this]() { return !Me()->Vehicle; });
	GoTo(TEXT("the barrier"), [Block]() { return Block(false); });
	Step(TEXT("C barrier packed away"), [this, Block]() { Me()->Interaction->InputPressed(Block(false)); }, [this, Block]() { return !Block(false) && PS()->Inventory.Count(TEXT("Roadblock")) == 2; }, 15.0);

	// Ramming, in the other lane (clear of the spike strip): one hit at full speed dents the barrier and stops the
	// car; it backs up and a second run breaks through.
	// The Runner drives out in this lane on the same server: wait until no other Raider is still on the way.
	Step(TEXT("the road out is clear"), nullptr, [this]()
	{
		for (TActorIterator<ALOPlayerState> It(GetWorld()); It; ++It)
		{
			if (*It != PS() && It->PlayerRole == ELOPlayerRole::Raider)
			{
				return false;
			}
		}
		return true;
	}, 90.0);
	FaceEast(TEXT("the other lane"), FVector(12600, -330, 110));
	Step(TEXT("C barrier set in the other lane"), [Use]() { Use(TEXT("Roadblock")); }, [this, Block]() { return Block(false) && Block(false)->GetActorLocation().Y < 0.0 && PS()->Inventory.Count(TEXT("Roadblock")) == 1; });
	Board(FVector(10200, -330, 120));
	Step(TEXT("C a full-speed ram dents the barrier"), [this]() { Key(EKeys::W, true); }, [this, Block]() { return Block(false) && Block(false)->Health < 60.f; }, 20.0);
	After(TEXT("C the dented barrier still stops the car"), 1.5, nullptr, [this, Block]() { return Block(false) && Me()->Vehicle && Me()->Vehicle->GetActorLocation().X < Block(false)->GetActorLocation().X; });
	After(TEXT("backs up"), 3.0, [this]() { Key(EKeys::W, false); Key(EKeys::S, true); }, [this, Block]() { return Block(false) && Me()->Vehicle && Me()->Vehicle->GetActorLocation().X < Block(false)->GetActorLocation().X - 900.0; });
	Step(TEXT("C a second ram breaks through"), [this]() { Key(EKeys::S, false); Key(EKeys::W, true); }, [this, Block]() { return !Block(false) && Me()->Vehicle && Me()->Vehicle->GetActorLocation().X > 13100.0; }, 25.0);
	Step(TEXT("stops"), [this]() { Key(EKeys::W, false); }, [this]() { return Me()->Vehicle && FMath::Abs(Me()->Vehicle->GetSpeed()) < 60.f; }, 20.0);
}

// ---------------------------------------------------------------- Safe area: supply terminals, locker, gates, casino

void ULOTestDriver::BuildSafe()
{
	auto Rook = [this]() { return FindDesk(uint8(ELODeskService::Kit)); };
	auto StashDesk = [this]() { return FindDesk(uint8(ELODeskService::Stash)); };
	// A spot just inside the North gate's box on the side of the given marker, so the gate sends the player across.
	auto GateSide = [this](const TCHAR* Marker)
	{
		const AActor* Gate = FindNamed(ALOSafeGate::StaticClass(), NAME_None);
		const FName Tag(Marker);
		for (TActorIterator<ATargetPoint> It(GetWorld()); Gate && It; ++It)
		{
			if (It->ActorHasTag(Tag))
			{
				return Gate->GetActorLocation() + (It->GetActorLocation() - Gate->GetActorLocation()).GetSafeNormal2D() * 150.0;
			}
		}
		return FVector::ZeroVector;
	};
	auto Near = [this](const TCHAR* Marker)
	{
		const FName Tag(Marker);
		for (TActorIterator<ATargetPoint> It(GetWorld()); It; ++It)
		{
			if (It->ActorHasTag(Tag))
			{
				return FVector::Dist2D(It->GetActorLocation(), Me()->GetActorLocation()) < 400.0;
			}
		}
		return false;
	};
	auto Locker = [this]() { return FindNamed(ALOLocker::StaticClass(), NAME_None); };
	// The compound's own travel terminal: the nearest one, not the city's.
	auto Board = [this]() -> AActor*
	{
		AActor* Best = nullptr;
		for (TActorIterator<ALOTravelTerminal> It(GetWorld()); It; ++It)
		{
			if (!Best || FVector::DistSquared(It->GetActorLocation(), Me()->GetActorLocation()) < FVector::DistSquared(Best->GetActorLocation(), Me()->GetActorLocation()))
			{
				Best = *It;
			}
		}
		return Best;
	};
	auto Close = [this]() { PC()->SetPage(ELOMenuPage::None); };
	auto Carried = [this]() { return PS()->Inventory.Items.Num(); };
	FString ServerC;
	FParse::Value(FCommandLine::Get(), TEXT("LOServerC="), ServerC);

	Step(TEXT("P arrives in the safe area with nothing"), []() { ULOUserSettings::Get().InteractMode = ELOInteractMode::Press; ULOUserSettings::Get().InteractKey = EKeys::E; }, [this, Carried]()
	{
		return InSafeArea() && Carried() == 0 && !PS()->bStarterKitClaimed;
	}, 60.0);
	After(TEXT("P masks are refused in the safe area"), 1.5, [this]() { Tap(EKeys::M); }, [this]() { return PS()->IsProtectedSettler() && !PS()->bMaskOn; });
	After(TEXT("P kit is refused away from the supply terminal"), 1.5, [this]() { PC()->ServerClaimKit(); }, [this, Carried]() { return Carried() == 0; });
	GoTo(TEXT("supply terminal"), Rook);
	Step(TEXT("P E opens the supply terminal"), [this]() { Tap(EKeys::E); }, [this]() { return PC()->GetPage() == ELOMenuPage::Kit; });
	Step(TEXT("P the terminal gives the first kit"), [this]() { PC()->ServerClaimKit(); }, [this, Carried]() { LOTest::Secured = Carried(); return PS()->bStarterKitClaimed && Carried() > 0; });
	After(TEXT("P no second kit"), 1.5, [this]() { PC()->ServerClaimKit(); }, [Carried]() { return Carried() == LOTest::Secured; });
	auto EatRation = [this]()
	{
		const FLOItemInstance* Ration = PS()->Inventory.Items.FindByPredicate([](const FLOItemInstance& I) { return I.ItemId == TEXT("Rations"); });
		if (Ration)
		{
			PC()->ServerUseItem(Ration->InstanceId);
		}
	};
	After(TEXT("P a ration is refused at full health"), 1.5, EatRation, [this]() { return PS()->Inventory.Count(TEXT("Rations")) == 2; });
	Step(TEXT("P hurt"), [this]() { PC()->ServerTestHurt(); }, [this]() { LOTest::StepValue = Me()->Health; return Me()->Health < Me()->GetMaxHealth(); });
	Step(TEXT("P eating a ration heals a little"), EatRation, [this, Carried]()
	{
		LOTest::Secured = Carried();
		return PS()->Inventory.Count(TEXT("Rations")) == 1 && FMath::IsNearlyEqual(Me()->Health, float(LOTest::StepValue) + 15.f, 0.5f);
	});

	Step(TEXT("P conversation closed"), Close, [this]() { return PC()->GetPage() == ELOMenuPage::None; });
	GoTo(TEXT("locker"), Locker);
	Step(TEXT("P E opens the locker"), [this]() { Tap(EKeys::E); }, [this]() { return PC()->GetPage() == ELOMenuPage::Locker; });
	After(TEXT("P a failed save changes nothing"), 1.5, [this]()
	{
		PC()->ServerTestFailSaves(true);
		PC()->ServerLockerMove(PS()->Inventory.Items[0].InstanceId, true);
	}, [this, Carried]() { return PS()->Locker.Items.IsEmpty() && Carried() == LOTest::Secured; });
	Step(TEXT("P item stored once saves work again"), [this]()
	{
		PC()->ServerTestFailSaves(false);
		PC()->ServerLockerMove(PS()->Inventory.Items[0].InstanceId, true);
	}, [this, Carried]() { return PS()->Locker.Items.Num() == 1 && Carried() == LOTest::Secured - 1; });

	Step(TEXT("P locker closed"), Close, [this]() { return PC()->GetPage() == ELOMenuPage::None; });
	GoTo(TEXT("travel terminal"), Board);
	After(TEXT("P locker is refused from a distance"), 1.5, [this]() { PC()->ServerLockerMove(PS()->Locker.Items[0].InstanceId, false); }, [this]() { return PS()->Locker.Items.Num() == 1; });
	Step(TEXT("P E opens the travel board"), [this]() { Tap(EKeys::E); }, [this]() { return PC()->GetPage() == ELOMenuPage::Travel; });
	After(TEXT("P closed destination keeps the player here"), 1.5, [this]() { PC()->ServerTravelTo(TEXT("Outskirts")); }, [this]() { return InSafeArea(); });
	Step(TEXT("P travel board closed"), Close, [this]() { return PC()->GetPage() == ELOMenuPage::None; });

	// Out through the North gate on foot and back in: a fade and a move to the far side, same map.
	Step(TEXT("P walks out through the North gate"), [this, GateSide]() { PC()->ServerTestTeleport(GateSide(TEXT("SafeGate_North_In")) + FVector(0, 0, 60)); }, [this, Near, Carried]()
	{
		return Near(TEXT("SafeGate_North_Out")) && !InSafeArea() && Carried() == LOTest::Secured - 1;
	}, 15.0);
	Step(TEXT("P comes back in through the gate"), [this, GateSide]() { PC()->ServerTestTeleport(GateSide(TEXT("SafeGate_North_Out")) + FVector(0, 0, 60)); }, [this, Near]()
	{
		return Near(TEXT("SafeGate_North_In")) && InSafeArea();
	}, 15.0);
	GoTo(TEXT("locker again"), Locker);
	Step(TEXT("P item taken back"), [this]() { PC()->ServerLockerMove(PS()->Locker.Items[0].InstanceId, false); }, [this, Carried]() { return PS()->Locker.Items.IsEmpty() && Carried() == LOTest::Secured; });
	Step(TEXT("P kit state kept after rejoining"), [this, ServerC]() { Connect(ServerC + TEXT("?PlayerKey=") + PS()->GetPlayerName()); }, [this, Carried]()
	{
		return LOTest::bNewSession && Me() && PS()->bStarterKitClaimed && Carried() == LOTest::Secured && PS()->Locker.Items.IsEmpty();
	}, 90.0);

	// Roulette in the safe area's casino: chips, one spin, cash out.
	Step(TEXT("P has cash"), [this]() { PC()->ServerTestGive(TEXT("Rations"), 1, 5000); }, [this]() { return PS()->Currency >= 5000; });
	GoTo(TEXT("roulette table"), [this]() { return FindNamed(ALORouletteTable::StaticClass(), NAME_None); }, [this]() { return PC()->Candidate.Get() == FindNamed(ALORouletteTable::StaticClass(), NAME_None); });
	Step(TEXT("P E opens the roulette table"), [this]()
	{
		UE_LOG(LogLastOut, Display, TEXT("TEST note: E aims at %s, page %d"), *GetNameSafe(PC()->Candidate.Get()), int32(PC()->GetPage()));
		Tap(EKeys::E);
	}, [this]()
	{
		const bool bOk = PC()->GetPage() == ELOMenuPage::Money && PC()->MoneyPlace == ELOMoneyPlace::Casino;
		if (!bOk && GetWorld()->GetTimeSeconds() > LOTest::StepValue + 3.0)
		{
			LOTest::StepValue = GetWorld()->GetTimeSeconds();
			UE_LOG(LogLastOut, Display, TEXT("TEST note: page %d place %d, E aims at %s"), int32(PC()->GetPage()), int32(PC()->MoneyPlace), *GetNameSafe(PC()->Candidate.Get()));
		}
		return bOk;
	});
	Step(TEXT("P buys chips"), [this]() { LOTest::Currency = PS()->Currency; PC()->ServerMoney(uint8(ELOMoneyAction::BuyChips), 2000); }, [this]()
	{
		return PS()->Chips == 2000 && PS()->Currency == LOTest::Currency - 2000;
	});
	Step(TEXT("P one spin on red, settled by the server"), [this]() { LOTest::Contested = PS()->Spins; PC()->ServerRoulette(uint8(ELORouletteBet::Red), 0, 1000); }, [this]()
	{
		return PS()->Spins == LOTest::Contested + 1 && PS()->LastPocket >= 0 && PS()->Chips == 1000 + PS()->LastReturned
			&& PS()->LastReturned == 1000 * LOCasino::Multiplier(ELORouletteBet::Red, 0, PS()->LastPocket);
	});
	After(TEXT("P stake over the chips is refused"), 1.5, [this]() { LOTest::Secured = int32(PS()->Chips); PC()->ServerRoulette(uint8(ELORouletteBet::Black), 0, 50000); }, [this]() { return PS()->Chips == LOTest::Secured; });
	Step(TEXT("P cashes out"), [this]() { PC()->ServerMoney(uint8(ELOMoneyAction::CashChips), 0); }, [this]()
	{
		return PS()->Chips == 0 && PS()->Currency == LOTest::Currency - 2000 + 1000 + PS()->LastReturned;
	});
	Step(TEXT("P leaves the table"), Close, [this]() { return PC()->GetPage() == ELOMenuPage::None; });

	// Blackjack beside it: chips, a hand dealt and played out, cash out.
	GoTo(TEXT("blackjack table"), [this]() { return FindNamed(ALOBlackjackTable::StaticClass(), NAME_None); }, [this]() { return PC()->Candidate.Get() == FindNamed(ALOBlackjackTable::StaticClass(), NAME_None); });
	Step(TEXT("P E opens the blackjack table"), [this]() { Tap(EKeys::E); }, [this]() { return PC()->GetPage() == ELOMenuPage::Blackjack; });
	Step(TEXT("P buys chips at blackjack"), [this]() { LOTest::Currency = PS()->Currency; PC()->ServerMoney(uint8(ELOMoneyAction::BuyChips), 1000); }, [this]()
	{
		return PS()->Chips == 1000 && PS()->Currency == LOTest::Currency - 1000;
	});
	Step(TEXT("P a hand is dealt"), [this]() { LOTest::Contested = PS()->Blackjack.Round; PC()->ServerBlackjack(uint8(ELOBlackjackAction::Deal), 1000); }, [this]()
	{
		const FLOBlackjackHand& H = PS()->Blackjack;
		return H.Round == LOTest::Contested + 1 && H.Player.Num() == 2 && H.Dealer.Num() >= 2 && (H.bDone || (H.Dealer[1] == 255 && PS()->Chips == 0));
	});
	Step(TEXT("P stands and the hand is paid"), [this]() { if (!PS()->Blackjack.bDone) { PC()->ServerBlackjack(uint8(ELOBlackjackAction::Stand), 0); } }, [this]()
	{
		const FLOBlackjackHand& H = PS()->Blackjack;
		return H.bDone && H.Dealer.Num() >= 2 && H.Dealer[1] != 255 && PS()->Chips == H.Returned && (H.Returned == 0 || H.Returned == 1000 || H.Returned == 2000 || H.Returned == 2500);
	});
	After(TEXT("P no move after the hand"), 1.5, [this]() { LOTest::Secured = int32(PS()->Chips); PC()->ServerBlackjack(uint8(ELOBlackjackAction::Hit), 0); }, [this]() { return PS()->Chips == LOTest::Secured && PS()->Blackjack.bDone; });
	Step(TEXT("P cashes out at blackjack"), [this]() { PC()->ServerMoney(uint8(ELOMoneyAction::CashChips), 0); }, [this]() { return PS()->Chips == 0 && PS()->Currency == LOTest::Currency - 1000 + PS()->Blackjack.Returned; });
	Step(TEXT("P leaves blackjack"), Close, [this]() { return PC()->GetPage() == ELOMenuPage::None; });

	// The barter door: three wire and cash for a green key.
	Step(TEXT("P has wire"), [this]() { PC()->ServerTestGive(TEXT("Wire"), 3, 0); }, [this]() { return PS()->Inventory.Count(TEXT("Wire")) >= 3; });
	GoTo(TEXT("barter door"), [this]() { return FindNamed(ALOBarterDoor::StaticClass(), NAME_None); });
	Step(TEXT("P E knocks on the door"), [this]() { Tap(EKeys::E); }, [this]() { return PC()->GetPage() == ELOMenuPage::Barter; });
	Step(TEXT("P trades wire for a green key"), [this]() { LOTest::Currency = PS()->Currency; PC()->ServerBarter(0); }, [this]()
	{
		return PS()->Inventory.Count(TEXT("KeyGreen")) == 1 && PS()->Currency == LOTest::Currency - LOBarter::Deals()[0].Cash;
	});
	Step(TEXT("P walks away"), Close, [this]() { return PC()->GetPage() == ELOMenuPage::None; });

	// Cash Stash terminal: one row of six $25k stacks, safe from arrests; more rows are bought.
	Step(TEXT("P has a lot of cash"), [this]() { LOTest::Currency = PS()->Currency; PC()->ServerTestGive(TEXT("Rations"), 1, 300000); }, [this]() { return PS()->Currency == LOTest::Currency + 300000; });
	After(TEXT("P the stash is refused away from its terminal"), 1.5, [this]() { PC()->ServerStash(uint8(ELOStashAction::Deposit), 0); }, [this]() { return PS()->Stash == 0; });
	GoTo(TEXT("Cash Stash terminal"), StashDesk);
	Step(TEXT("P E opens the Cash Stash"), [this]() { Tap(EKeys::E); }, [this]() { return PC()->GetPage() == ELOMenuPage::Stash && PS()->StashRows == 1; });
	Step(TEXT("P stashes what fits in the first row"), [this]() { LOTest::Currency = PS()->Currency; PC()->ServerStash(uint8(ELOStashAction::Deposit), 0); }, [this]()
	{
		return PS()->Stash == LOStash::Capacity(1) && PS()->Currency == LOTest::Currency - LOStash::Capacity(1);
	});
	After(TEXT("P a full stash takes no more"), 1.5, [this]() { PC()->ServerStash(uint8(ELOStashAction::Deposit), 1000); }, [this]() { return PS()->Stash == LOStash::Capacity(1); });
	Step(TEXT("P buys a second row"), [this]() { LOTest::Currency = PS()->Currency; PC()->ServerStash(uint8(ELOStashAction::AddRow), 0); }, [this]()
	{
		return PS()->StashRows == 2 && PS()->Currency == LOTest::Currency - LOStash::NextRowPrice(1);
	});
	Step(TEXT("P takes one stack back"), [this]() { LOTest::Currency = PS()->Currency; PC()->ServerStash(uint8(ELOStashAction::Take), LOStash::StackSize); }, [this]()
	{
		return PS()->Stash == LOStash::Capacity(1) - LOStash::StackSize && PS()->Currency == LOTest::Currency + LOStash::StackSize;
	});
	Step(TEXT("P stash kept after rejoining"), [this, ServerC]() { Connect(ServerC + TEXT("?PlayerKey=") + PS()->GetPlayerName()); }, [this]()
	{
		return LOTest::bNewSession && Me() && PS()->Stash == LOStash::Capacity(1) - LOStash::StackSize && PS()->StashRows == 2;
	}, 90.0);
}

// ---------------------------------------------------------------- Process killed before extraction (the script does the killing)

void ULOTestDriver::BuildCrash(bool bRejoin)
{
	auto Target = [this]() { return FindNamed(ALOSupplyTarget::StaticClass(), TEXT("Test3")); };
	Step(TEXT("spawned"), []() { ULOUserSettings::Get().InteractMode = ELOInteractMode::Press; ULOUserSettings::Get().InteractKey = EKeys::E; }, [this]() { return Me() != nullptr; }, 60.0);
	if (bRejoin)
	{
		Step(TEXT("M5 after a crash: nothing secured, role reset"), nullptr, [this]()
		{
			return PS()->IsProtectedSettler() && PS()->Inventory.Items.IsEmpty() && PS()->CompletedExtractions == 0 && PS()->Currency == 0;
		});
		GoTo(TEXT("where the loot was left"), Target);
		Step(TEXT("M5 crashed player's loot was left in one container"), nullptr, [this]() { return CountContainers() == 1; });
		return;
	}
	GoTo(TEXT("supply target"), Target);
	Step(TEXT("masked"), [this]() { Tap(EKeys::M); }, [this]() { return PS()->bMaskOn; });
	Step(TEXT("holding contested loot"), [this]() { Tap(EKeys::E); }, [this]() { return PS()->Inventory.CountContested() > 0; });
	Step(TEXT("wait to be killed by the script"), nullptr, []() { return false; }, 120.0);
}
