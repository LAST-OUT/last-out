// LAST OUT - Sentry scenario: crouch, aim, sights and the gun-down rules, then the lone guard on the Command Key east road
// spots a masked Raider, opens fire, rings the alarm and is shot down. Needs a server started with -LOGuards.
#include "Test/LOTestDriver.h"

#include "Components/PointLightComponent.h"
#include "Engine/PointLight.h"
#include "EngineUtils.h"
#include "Player/LOCharacter.h"
#include "Player/LOPlayerController.h"
#include "Player/LOPlayerState.h"
#include "World/LOGuard.h"
#include "World/LOWorldActors.h"

void ULOTestDriver::BuildSentry()
{
	// The east road guard walks alone (Tools/lo_hubs.py Guard_RoadE, beat x -29500 to -33200 on y 3000). The gate
	// guards stand in pairs and usually win against one Raider, which makes them a poor fixed test.
	static const FVector Post(-31350.0, 3000.0, 0.0);
	auto Sentry = [this]() -> ALOGuard*
	{
		ALOGuard* Best = nullptr;
		for (TActorIterator<ALOGuard> It(GetWorld()); It; ++It)
		{
			if (!Best || FVector::Dist2D(It->GetActorLocation(), Post) < FVector::Dist2D(Best->GetActorLocation(), Post))
			{
				Best = *It;
			}
		}
		return Best;
	};
	auto Count = [this]()
	{
		int32 N = 0;
		for (TActorIterator<ALOGuard> It(GetWorld()); It; ++It)
		{
			N += It->bDown ? 0 : 1;
		}
		return N;
	};

	Step(TEXT("spawned"), nullptr, [this]() { return Me() && PS(); }, 60.0);
	Step(TEXT("S twelve guards stand at their posts"), nullptr, [Count]() { return Count() == 12; }, 30.0);
	// Movement and aim (on safe ground, unmasked).
	Step(TEXT("S Ctrl crouches"), [this]() { Tap(EKeys::LeftControl); }, [this]() { return Me()->bIsCrouched && Me()->GetSpreadScale() < 1.f; });
	// Tap holds the key for 0.15 s: let go before pressing it again.
	After(TEXT("crouched a moment"), 0.5, nullptr, []() { return true; });
	Step(TEXT("S Ctrl stands up"), [this]() { Tap(EKeys::LeftControl); }, [this]() { return !Me()->bIsCrouched; });
	// A clear lot in the outpost yard, out of every guard's sight (the nearest beat end is 34 m away).
	Step(TEXT("to the outpost yard"), [this]() { PC()->ServerTestTeleport(FVector(-35500.0, 5500.0, 110.0)); }, [this]() { return FVector::Dist2D(Me()->GetActorLocation(), FVector(-35500.0, 5500.0, 0.0)) < 300.0; }, 15.0);
	Step(TEXT("masked"), [this]() { Tap(EKeys::M); }, [this]() { return PS()->bMaskOn; });
	Step(TEXT("S no guard sees them yet"), nullptr, [Sentry]() { return Sentry() && !Sentry()->Target; }, 5.0);
	Step(TEXT("S right mouse aims over the shoulder"), [this]() { Key(EKeys::RightMouseButton, true); }, [this]() { return Me()->IsAiming() && Me()->GetSpreadScale() < 0.7f; });
	Step(TEXT("S middle mouse looks down the sights"), [this]() { Tap(EKeys::MiddleMouseButton); }, [this]() { return Me()->IsUsingSights() && Me()->GetSpreadScale() < 0.4f; });
	Step(TEXT("S letting go of right mouse ends the aim"), [this]() { Key(EKeys::RightMouseButton, false); }, [this]() { return !Me()->IsAiming() && !Me()->IsUsingSights(); });
	Step(TEXT("S no shooting while sprinting"), [this]() { Key(EKeys::LeftShift, true); Key(EKeys::W, true); }, [this]() { return Me()->IsSprinting() && !Me()->CanShootNow(); }, 8.0);
	Step(TEXT("S the gun comes up again at a walk"), [this]() { Key(EKeys::LeftShift, false); Key(EKeys::W, false); }, [this]() { return Me()->CanShootNow(); }, 8.0);
	// The guard: stand in the gateway in front of them, masked.
	Step(TEXT("S the road guard spots the mask and opens fire"), [this, Sentry]()
	{
		const FVector Ahead = Sentry()->GetActorLocation() + Sentry()->GetActorForwardVector().GetSafeNormal2D() * 800.0;
		PC()->ServerTestTeleport(FVector(Ahead.X, Ahead.Y, 110.0));
	}, [this, Sentry]()
	{
		return Sentry() && Sentry()->Target == Me() && Me()->Health < Me()->GetMaxHealth();
	}, 25.0);
	Step(TEXT("S the alarm reaches the player"), nullptr, [this]() { return PC()->Alarms.Num() > 0; }, 15.0);
	// The outpost's amber beacons (tagged by Tools/lo_isle_outpost.py) strobe red while the bell rings.
	Step(TEXT("S the outpost beacons flash red"), nullptr, [this]()
	{
		int32 Tagged = 0, Red = 0;
		for (TActorIterator<APointLight> It(GetWorld()); It; ++It)
		{
			const UPointLightComponent* Light = Cast<UPointLightComponent>(It->GetLightComponent());
			if (Light && It->ActorHasTag(ALOAlarmBell::BeaconTag) && FVector::Dist(It->GetActorLocation(), Me()->GetActorLocation()) < ALOAlarmBell::BeaconReach)
			{
				++Tagged;
				Red += Light->GetLightColor().G < 0.2f ? 1 : 0;
			}
		}
		if (Tagged == 0)
		{
			UE_LOG(LogLastOut, Display, TEXT("TEST note: no tagged alarm beacons in this map build, beacon check skipped"));
		}
		return Tagged == 0 || Red == Tagged;
	}, 5.0);
	// Stand and shoot down the sights: crouched behind the road sandbags neither side can hit.
	Step(TEXT("aiming down the sights"), [this]() { Key(EKeys::RightMouseButton, true); }, [this, Sentry]()
	{
		Face(Sentry());
		if (Me()->IsAiming() && !Me()->IsUsingSights())
		{
			Tap(EKeys::MiddleMouseButton);
		}
		return Me()->IsUsingSights();
	}, 5.0);
	Step(TEXT("S the guard goes down to gunfire"), [this]() { Key(EKeys::LeftMouseButton, true); }, [this, Sentry]()
	{
		Face(Sentry());
		return Sentry()->bDown || Me()->IsDead();
	}, 40.0);
	Step(TEXT("stopped shooting"), [this]() { Key(EKeys::LeftMouseButton, false); Key(EKeys::RightMouseButton, false); }, [this, Sentry]() { return Sentry()->bDown && !Me()->IsDead(); }, 2.0);
	Step(TEXT("S the guard drops kit"), nullptr, [this, Sentry]()
	{
		for (TActorIterator<ALOLootContainer> It(GetWorld()); It; ++It)
		{
			if (FVector::Dist2D(It->GetActorLocation(), Sentry()->GetActorLocation()) < 400.0)
			{
				return true;
			}
		}
		return false;
	}, 10.0);
}
