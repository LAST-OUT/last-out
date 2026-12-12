// LAST OUT - Swim scenario: the sea off the Raven's Gate beach. Into the water from the air, float with the head out,
// no guns in the water, Ctrl dives and Space comes back up, breath runs down under water and drowning hurts, then swim
// back to the beach and walk out. Ground and tunnels under the sea level stay dry. Runs on a server without guards.
#include "Test/LOTestDriver.h"

#include "GameFramework/CharacterMovementComponent.h"
#include "Player/LOCharacter.h"
#include "Player/LOPlayerController.h"
#include "World/LOWater.h"

void ULOTestDriver::BuildSwim()
{
	// Open water 30 m along the beach from the pier, about 2.5 m deep, with the beach to the east (+X).
	static const FVector Sea(-11600.0, 1500.0, 40.0);
	auto Water = [this]() { return ULOWaterSubsystem::Get(Me()); };
	auto Surface = [Water](const FVector& At) { float Z = 0.f; return Water() && Water()->SurfaceAt(At, Z) ? TOptional<float>(Z) : TOptional<float>(); };
	auto EyesOut = [this, Surface]() { const TOptional<float> Z = Surface(Me()->GetActorLocation()); return Z && Me()->GetPawnViewLocation().Z > *Z; };
	auto EyesUnder = [this]() { return Me()->IsUnderWater(); };

	Step(TEXT("spawned"), nullptr, [this]() { return Me() != nullptr; }, 60.0);
	Step(TEXT("W the map has a sea"), nullptr, [Water]() { return Water() && Water()->CountSeas() > 0; });
	Step(TEXT("W ground under the sea level is not water"), nullptr, [Surface]()
	{
		// Under the coast road, and deep under the town: both have solid ground over them.
		return !Surface(FVector(-8150.0, 1500.0, -300.0)) && !Surface(FVector(0.0, 0.0, -600.0));
	});
	Step(TEXT("W drops into the sea and swims"), [this]() { PC()->ServerTestTeleport(Sea); }, [this]() { return Me()->IsSwimming(); }, 20.0);
	Step(TEXT("W floats with the eyes out of the water"), nullptr, [this, EyesOut]()
	{
		return EyesOut() && FMath::Abs(Me()->GetVelocity().Z) < 15.0;
	}, 15.0);
	Step(TEXT("W no shooting or aiming in the water"), [this]() { Me()->SetAim(true); }, [this]() { return !Me()->CanShootNow() && !Me()->bAiming; });
	Step(TEXT("W breath full at the surface"), nullptr, [this]() { return Me()->Breath >= ALOCharacter::MaxBreath - 0.01f; });

	Step(TEXT("W Ctrl dives under"), [this]() { Tap(EKeys::LeftControl); }, EyesUnder, 10.0);
	After(TEXT("W breath runs down under water"), 3.0, nullptr, [this]() { return Me()->Breath < ALOCharacter::MaxBreath - 1.5f && Me()->IsSwimming(); });
	Step(TEXT("W out of breath, drowning hurts"), nullptr, [this]() { return Me()->Breath <= 0.f && Me()->Health < ALOCharacter::MaxHealth; }, 30.0);
	Step(TEXT("W Space comes back up"), [this]() { Tap(EKeys::SpaceBar); }, EyesOut, 15.0);
	Step(TEXT("W breath fills again at the surface"), nullptr, [this]() { return Me()->Breath >= ALOCharacter::MaxBreath - 0.01f; }, 15.0);
	Step(TEXT("W still alive"), nullptr, [this]() { return !Me()->bDead; });

	Step(TEXT("W swims to the beach and walks out"), [this]()
	{
		PC()->SetControlRotation(FRotator::ZeroRotator);
		Key(EKeys::W, true);
	}, [this]() { return Me()->GetCharacterMovement()->IsMovingOnGround() && !Me()->IsSwimming(); }, 30.0);
	Step(TEXT("W on dry land"), [this]() { Key(EKeys::W, false); }, [this, Surface]() { return !Surface(Me()->GetActorLocation()); }, 10.0);
}
