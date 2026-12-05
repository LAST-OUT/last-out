// LAST OUT - building doors. Swing or slide open by themselves when anyone comes close, and close again behind them.
// Every machine works it out from the people it can see, so nothing is replicated. Doors never block people.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "LODoor.generated.h"

class UStaticMeshComponent;

UCLASS()
class LAST_OUT_API ALODoor : public AActor
{
	GENERATED_BODY()

public:
	ALODoor();
	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void Tick(float DeltaSeconds) override;

	/** Width and height of the opening, cm. The actor sits at the middle of the doorway, on the floor. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Last Out") FVector2D Size = FVector2D(100.f, 220.f);
	/** Sliding glass pair (shops) instead of one swinging leaf. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Last Out") bool bSlide = false;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Last Out") TObjectPtr<UMaterialInterface> LeafMaterial;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Last Out") TObjectPtr<UMaterialInterface> HandleMaterial;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Last Out") float OpenDistance = 260.f;

private:
	void Layout();

	UPROPERTY(VisibleAnywhere) TObjectPtr<USceneComponent> Root;
	UPROPERTY(VisibleAnywhere) TObjectPtr<USceneComponent> HingeA;
	UPROPERTY(VisibleAnywhere) TObjectPtr<USceneComponent> HingeB;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> LeafA;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> LeafB;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> HandleA;

	float Open = 0.f;
	float Check = 0.f;
	bool bWantOpen = false;
	/** Which way to swing, so the door turns away from whoever opened it. */
	float SwingSign = 1.f;
};
