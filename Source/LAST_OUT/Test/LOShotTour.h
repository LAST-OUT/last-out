// LAST OUT - takes pictures of the running map: -LOShots=x,y,z,yaw,pitch;x,y,z,yaw,pitch  -LOCast puts sample people at the first spot.
#pragma once

#include "CoreMinimal.h"
#include "Player/LOBody.h"
#include "Subsystems/WorldSubsystem.h"
#include "LOShotTour.generated.h"

class ACameraActor;

UCLASS()
class ULOShotTour : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override { RETURN_QUICK_DECLARE_CYCLE_STAT(ULOShotTour, STATGROUP_Tickables); }

private:
	void SpawnCast(const FTransform& Camera);
	void ShootItems(UWorld* World);

	UPROPERTY(Transient) TObjectPtr<ACameraActor> Camera;
	TArray<FString> Spots;
	TArray<TPair<TWeakObjectPtr<ULOBodyComponent>, FLOPose>> People;
	int32 Index = -1;
	double NextAt = 0.0;
	TArray<float> Frames;
	/** Game thread, render thread and GPU milliseconds, summed over the same frames. */
	double GameMs = 0.0, RenderMs = 0.0, GpuMs = 0.0, Draws = 0.0;
	bool bTaken = false;
};