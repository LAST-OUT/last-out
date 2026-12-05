// LAST OUT - background residents and workers. Scenery only: no collision, no damage, no alerts, no AI.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "LOAmbientNpc.generated.h"

class ULOBodyComponent;

/**
 * Walks a closed route. The position is worked out from server time on each client, so everyone sees the same
 * people in the same places without any network traffic.
 */
UCLASS()
class LAST_OUT_API ALOAmbientNpc : public AActor
{
	GENERATED_BODY()

public:
	ALOAmbientNpc();
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Last Out") TObjectPtr<ULOBodyComponent> Person;

	/** Settler, Worker or Guard. Picks the clothes; the rest of the look comes from where they were placed. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Last Out") FName Kind = TEXT("Settler");
	/** Points relative to where the actor is placed. The actor's own spot is the first point. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Last Out", meta = (MakeEditWidget)) TArray<FVector> Route;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Last Out") float Speed = 110.f;
	/** Seconds spent standing at every point. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Last Out") float PauseSeconds = 2.f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Last Out") float TimeOffset = 0.f;

private:
	TArray<FVector> Points;
	double LoopSeconds = 0.0;
};