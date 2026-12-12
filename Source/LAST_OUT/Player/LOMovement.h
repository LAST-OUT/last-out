// LAST OUT - player movement with swimming. The sea comes from ULOWaterSubsystem (the map's sea surfaces), so the
// server and the owning client decide "in the water" the same way and moves stay predicted.
// In the water: swim on the surface, sprint swims faster, crouch dives and jump comes back up (buoyancy does the rest).
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "LOMovement.generated.h"

UCLASS()
class LAST_OUT_API ULOMovement : public UCharacterMovementComponent
{
	GENERATED_BODY()

public:
	ULOMovement();

	static constexpr float SwimSpeed = 280.f;
	static constexpr float SwimSprintSpeed = 420.f;

	/** The sea surface when the capsule's middle is in open water. */
	bool InSea(float& OutSurface) const;

	virtual APhysicsVolume* GetPhysicsVolume() const override;
	virtual float ImmersionDepth() const override;
	virtual void UpdateCharacterStateBeforeMovement(float DeltaSeconds) override;
	virtual FVector ConstrainInputAcceleration(const FVector& InputAcceleration) const override;

private:
	mutable FVector ProbedAt = FVector(FLT_MAX);
	mutable bool bProbedWet = false;
	mutable float ProbedSurface = 0.f;
};
