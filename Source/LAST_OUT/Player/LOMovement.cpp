#include "Player/LOMovement.h"

#include "GameFramework/Character.h"
#include "GameFramework/PhysicsVolume.h"
#include "World/LOWater.h"

ULOMovement::ULOMovement()
{
	MaxSwimSpeed = SwimSpeed;
	// Above 1 so a swimmer floats with the head out: the body settles about three quarters under.
	Buoyancy = 1.3f;
	GetNavAgentPropertiesRef().bCanSwim = true;
}

bool ULOMovement::InSea(float& OutSurface) const
{
	if (!UpdatedComponent)
	{
		return false;
	}
	// Asked many times per move; the answer only changes when the capsule does.
	const FVector At = UpdatedComponent->GetComponentLocation();
	if (!At.Equals(ProbedAt, 0.1))
	{
		ProbedAt = At;
		const ULOWaterSubsystem* Water = ULOWaterSubsystem::Get(this);
		bProbedWet = Water && Water->SurfaceAt(At, ProbedSurface);
	}
	OutSurface = ProbedSurface;
	return bProbedWet;
}

APhysicsVolume* ULOMovement::GetPhysicsVolume() const
{
	float Surface = 0.f;
	if (InSea(Surface))
	{
		if (const ULOWaterSubsystem* Water = ULOWaterSubsystem::Get(this))
		{
			return Water->GetWaterVolume();
		}
	}
	return Super::GetPhysicsVolume();
}

float ULOMovement::ImmersionDepth() const
{
	float Surface = 0.f;
	if (!CharacterOwner || !InSea(Surface))
	{
		return 0.f;
	}
	const float Half = CharacterOwner->GetSimpleCollisionHalfHeight();
	const float Feet = UpdatedComponent->GetComponentLocation().Z - Half;
	return FMath::Clamp((Surface - Feet) / FMath::Max(1.f, 2.f * Half), 0.f, 1.f);
}

void ULOMovement::UpdateCharacterStateBeforeMovement(float DeltaSeconds)
{
	Super::UpdateCharacterStateBeforeMovement(DeltaSeconds);
	if (!CharacterOwner || MovementMode == MOVE_None || CharacterOwner->GetLocalRole() == ROLE_SimulatedProxy)
	{
		return;
	}
	float Surface = 0.f;
	const bool bWet = InSea(Surface);
	if (bWet && CanEverSwim() && (IsMovingOnGround() || IsFalling()))
	{
		SetMovementMode(MOVE_Swimming);
	}
	else if (!bWet && IsSwimming())
	{
		// Out at the shore or a ladder: no diving on land.
		bWantsToCrouch = false;
		SetMovementMode(MOVE_Falling);
	}
}

FVector ULOMovement::ConstrainInputAcceleration(const FVector& InputAcceleration) const
{
	FVector Out = Super::ConstrainInputAcceleration(InputAcceleration);
	if (IsSwimming() && bWantsToCrouch)
	{
		// Diving: swim down as hard as ahead. Same answer whether this is raw input (client) or the acceleration the
		// server gets back, so the server's re-check of a move gives the same result.
		Out.Z = -FMath::Max3(Out.Size2D(), FMath::Abs(Out.Z), 1.0);
	}
	else if (IsSwimming() && ImmersionDepth() >= 1.f)
	{
		// Not diving and all the way under: swim for the surface; buoyancy alone is too slow to save a breath.
		Out.Z = FMath::Max3(Out.Size2D(), FMath::Abs(Out.Z), 1.0);
	}
	return Out;
}
