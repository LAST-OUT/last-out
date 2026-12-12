// LAST OUT - IsleLoot scenario: the island loot placed by Tools/lo_isle_loot.py, checked in a running game.
// A green key opens the Command Key bunker storeroom and its shelves pay out; a crate behind an outpost sandbag nest
// pays out; the Bravo Town gun store safe pays out and rings that shop's own alarm. Runs on a server without guards.
#include "Test/LOTestDriver.h"

#include "Interaction/LOInteraction.h"
#include "Player/LOCharacter.h"
#include "Player/LOPlayerController.h"
#include "Player/LOPlayerState.h"
#include "Player/LOUserSettings.h"
#include "World/LOWorldActors.h"

namespace LOTestIsle
{
	static int32 Contested = 0;
}

void ULOTestDriver::BuildIsleLoot()
{
	auto Spot = [this](const TCHAR* Tag) { const FName Name(Tag); return [this, Name]() { return Cast<ALOSupplyTarget>(FindNamed(ALOSupplyTarget::StaticClass(), Name)); }; };
	auto StoreDoor = [this]() { return Cast<ALOKeyDoor>(FindNamed(ALOKeyDoor::StaticClass(), TEXT("IsleKeyDoor_BunkerStore"))); };
	auto Shelves = Spot(TEXT("BunkerGreen1_Store"));
	auto Crate = Spot(TEXT("IsleOutpost1_BunkerCache"));
	auto Safe = Spot(TEXT("IsleTownSafe_GunStore"));
	// A raid pays out when hot goods arrive; the driver takes everything from the Loot page on its own. With a full
	// bag ("No room for everything") what did not fit waits in the spot, which is a payout too.
	auto Raid = [this](const FString& Name, TFunction<ALOSupplyTarget*()> Spot)
	{
		Step(Name, [this]() { LOTestIsle::Contested = PS()->Inventory.CountContested(); Tap(EKeys::E); }, [this, Spot]()
		{
			return PS()->Inventory.CountContested() > LOTestIsle::Contested || (Spot() && !Spot()->Contents.Items.IsEmpty());
		}, 30.0);
	};

	Step(TEXT("spawned"), []() { ULOUserSettings::Get().InteractMode = ELOInteractMode::Press; ULOUserSettings::Get().InteractKey = EKeys::E; }, [this]() { return Me() != nullptr; }, 60.0);
	Step(TEXT("I island loot is in this map build"), nullptr, [StoreDoor, Shelves, Crate, Safe]()
	{
		return StoreDoor() && Shelves() && Shelves()->LockedBy == StoreDoor() && Crate() && Safe();
	});
	Step(TEXT("masked"), [this]() { Tap(EKeys::M); }, [this]() { return PS()->bMaskOn; });

	// Command Key bunker: the storeroom shelves stay shut until the green key goes into the door.
	GoTo(TEXT("bunker storeroom door"), StoreDoor);
	After(TEXT("I locked without a key"), 1.5, [this]() { Tap(EKeys::E); }, [StoreDoor]() { return !StoreDoor()->bDepleted; });
	Step(TEXT("I shelves locked behind the door"), nullptr, [this, Shelves]() { FText Reason; return !Shelves()->CanInteract(Me(), Reason); });
	Step(TEXT("I carries a green key"), [this]() { PC()->ServerTestGive(TEXT("KeyGreen"), 1, 0); }, [this]() { return PS()->Inventory.Count(TEXT("KeyGreen")) == 1; });
	Step(TEXT("I the green key opens the storeroom"), [this]() { Tap(EKeys::E); }, [this, StoreDoor]()
	{
		return StoreDoor()->bDepleted && PS()->Inventory.Count(TEXT("KeyGreen")) == 0;
	}, 20.0);
	GoTo(TEXT("storeroom shelves"), Shelves, [this]() { return !Me()->Interaction->IsBusy(); });
	Raid(TEXT("I storeroom shelves yield loot"), Shelves);

	// Command Key yard: a crate behind a sandbag nest.
	GoTo(TEXT("outpost crate"), Crate, [this]() { return !Me()->Interaction->IsBusy(); });
	Raid(TEXT("I outpost crate yields loot"), Crate);

	// Bravo Town: the gun store's back-room safe, and the shop's own alarm.
	GoTo(TEXT("gun store safe"), Safe, [this]() { return !Me()->Interaction->IsBusy(); });
	Raid(TEXT("I gun store safe yields loot"), Safe);
	Step(TEXT("I the gun store alarm rings"), nullptr, [this, Safe]()
	{
		for (const TPair<FGuid, TPair<double, FLOAlarm>>& Ringing : PC()->Alarms)
		{
			if (FVector::Dist2D(Ringing.Value.Value.Location, Safe()->GetActorLocation()) < 1500.0)
			{
				return true;
			}
		}
		return false;
	}, 10.0);
}

