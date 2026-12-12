// LAST OUT - NpcKill scenario: background people can be shot. A Raider kills a walker on open ground; the body drops
// its "Npc<Kind>" loot, the kill raises Heat, the drop is looted, and the body goes after a while. People on safe
// ground cannot be hurt. Runs on a server without guards.
#include "Test/LOTestDriver.h"

#include "Components/CapsuleComponent.h"
#include "EngineUtils.h"
#include "Interaction/LOInteraction.h"
#include "Player/LOBody.h"
#include "Player/LOCharacter.h"
#include "Player/LOPlayerController.h"
#include "Player/LOPlayerState.h"
#include "Player/LOUserSettings.h"
#include "World/LOAmbientNpc.h"
#include "World/LOWorldActors.h"

namespace LOTestNpc
{
	static TWeakObjectPtr<ALOAmbientNpc> Victim;
	static TWeakObjectPtr<ALOLootContainer> Drop;
	static int32 Contested = 0;
}

void ULOTestDriver::BuildNpcKill()
{
	using namespace LOTestNpc;
	auto Npc = []() { return Victim.Get(); };
	auto AimAt = [this, Npc]()
	{
		FVector Eye;
		FRotator Rotation;
		PC()->GetPlayerViewPoint(Eye, Rotation);
		PC()->SetControlRotation((Npc()->Hitbox->GetComponentLocation() - Eye).Rotation());
	};

	Step(TEXT("spawned"), []() { ULOUserSettings::Get().InteractMode = ELOInteractMode::Press; ULOUserSettings::Get().InteractKey = EKeys::E; }, [this]() { return Me() != nullptr; }, 60.0);
	// The mask makes a Raider; Settlers never fight.
	Step(TEXT("masked"), [this]() { Tap(EKeys::M); }, [this]() { return PS()->bMaskOn && PS()->PlayerRole == ELOPlayerRole::Raider; });
	Step(TEXT("N a walker on open ground"), nullptr, [this]()
	{
		// The nearest person who walks a route where fighting is allowed.
		double Best = TNumericLimits<double>::Max();
		for (TActorIterator<ALOAmbientNpc> It(GetWorld()); It; ++It)
		{
			const double D = FVector::Dist(It->GetActorLocation(), Me()->GetActorLocation());
			if (It->Route.Num() > 0 && It->IsAlive() && It->CanBeHurtBy(PS()) && D < Best)
			{
				Best = D;
				Victim = *It;
			}
		}
		if (!Victim.IsValid())
		{
			int32 All = 0, Walkers = 0, Open = 0;
			for (TActorIterator<ALOAmbientNpc> It(GetWorld()); It; ++It)
			{
				++All;
				Walkers += It->Route.Num() > 0 ? 1 : 0;
				Open += ULOGameSettings::FindZone(ALOZoneVolume::GetZoneAt(GetWorld(), It->GetActorLocation())).bAllowPvP ? 1 : 0;
			}
			UE_LOG(LogLastOut, Display, TEXT("TEST people: %d, walking %d, on open ground %d, role %d"), All, Walkers, Open, int32(PS()->PlayerRole));
		}
		return Victim.IsValid();
	}, 20.0);
	Step(TEXT("N safe ground protects people"), nullptr, [this]()
	{
		for (TActorIterator<ALOAmbientNpc> It(GetWorld()); It; ++It)
		{
			if (!ULOGameSettings::FindZone(ALOZoneVolume::GetZoneAt(GetWorld(), It->GetActorLocation())).bAllowPvP)
			{
				return !It->CanBeHurtBy(PS());
			}
		}
		UE_LOG(LogLastOut, Display, TEXT("TEST note: no person stands on safe ground in this map"));
		return true;
	});
	Step(TEXT("N next to the walker"), [this, Npc]() { PC()->ServerTestTeleport(Npc()->GetActorLocation() + FVector(0, 0, 100)); }, [this, Npc]()
	{
		return FVector::Dist2D(Me()->GetActorLocation(), Npc()->GetActorLocation()) < 600.0;
	}, 10.0);
	Step(TEXT("aiming"), [this]() { Key(EKeys::RightMouseButton, true); }, [this, AimAt]() { AimAt(); return Me()->IsAiming(); }, 5.0);
	Step(TEXT("N the walker goes down to gunfire"), [this]() { Key(EKeys::LeftMouseButton, true); }, [this, Npc, AimAt]()
	{
		if (!Npc()->IsAlive())
		{
			return true;
		}
		AimAt();
		return false;
	}, 30.0);
	Step(TEXT("stopped shooting"), [this]() { Key(EKeys::LeftMouseButton, false); Key(EKeys::RightMouseButton, false); }, [Npc]() { return Npc()->State == ELONpcState::Dead; }, 2.0);
	Step(TEXT("N the body stays where it fell"), nullptr, [Npc]() { return !Npc()->Person->bHiddenInGame && FVector::Dist(Npc()->GetActorLocation(), FVector(Npc()->DeadAt)) < 1.0; });
	Step(TEXT("N killing a bystander is a crime"), nullptr, [this]() { return PS()->Heat > 0.f; }, 5.0);
	Step(TEXT("N the body drops loot"), nullptr, [this, Npc]()
	{
		for (TActorIterator<ALOLootContainer> It(GetWorld()); It; ++It)
		{
			if (FVector::Dist2D(It->GetActorLocation(), Npc()->GetActorLocation()) < 300.0)
			{
				Drop = *It;
				return true;
			}
		}
		return false;
	}, 10.0);
	GoTo(TEXT("the body's loot"), []() { return Drop.Get(); }, [this]() { return !Me()->Interaction->IsBusy(); });
	Step(TEXT("N the loot is taken"), [this]() { Contested = PS()->Inventory.CountContested(); Tap(EKeys::E); }, [this]()
	{
		return PS()->Inventory.CountContested() > Contested;
	}, 30.0);
	Step(TEXT("N the body is gone after a while"), nullptr, [Npc]() { return Npc()->State == ELONpcState::Gone && Npc()->Person->bHiddenInGame; }, 80.0);
}
