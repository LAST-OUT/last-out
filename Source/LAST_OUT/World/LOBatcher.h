// LAST OUT - draws the thousands of plain blocks the city is built from as a few instanced batches.
#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "LOBatcher.generated.h"

/**
 * At play start (not on a dedicated server), every static, untagged StaticMeshActor that shows a mesh
 * used many times in the level is drawn again by one instanced component per mesh, material, shadow
 * setting and 50 m cell. The original is hidden but keeps its collision, so nothing about play changes
 * and the saved level stays as the build scripts made it.
 * Below Epic shadow quality, lamps (point and spot lights) stop casting shadows; the sun still does.
 * -LONoBatch turns it all off (for comparing frame times).
 */
UCLASS()
class LAST_OUT_API ULOBatcher : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void OnWorldBeginPlay(UWorld& World) override;

	/** Meshes shown fewer times than this stay as they are. */
	static constexpr int32 MinRepeats = 8;
	static constexpr double CellSize = 5000.0;
};
