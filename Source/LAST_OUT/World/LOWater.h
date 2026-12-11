// LAST OUT - where the sea is. Built from the sea surface meshes already in the map (M_LO_Sea and its instances), so no
// volumes have to be placed and the server and every client agree on the water without sending anything.
#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "LOWater.generated.h"

class APhysicsVolume;

UCLASS()
class LAST_OUT_API ULOWaterSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	static ULOWaterSubsystem* Get(const UObject* WorldContext);

	/** The sea surface height over a point when the point is in open water: inside a sea's area, under its surface,
	 *  with nothing solid between it and the surface (tunnels, bunkers and ground under the sea level stay dry). */
	bool SurfaceAt(const FVector& Point, float& OutSurface) const;

	/** How many sea surfaces this map has. */
	int32 CountSeas() const;

	/** The water the movement component swims in. One per world, never placed in the map. */
	APhysicsVolume* GetWaterVolume() const;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	void Gather() const;

	mutable TArray<FBox> Seas;
	mutable bool bGathered = false;
	mutable TWeakObjectPtr<APhysicsVolume> Water;
};
