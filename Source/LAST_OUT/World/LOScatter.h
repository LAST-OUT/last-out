// LAST OUT - many copies of one mesh, drawn cheaply. Scenery only: nothing here blocks players or shots.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "LOScatter.generated.h"

class UHierarchicalInstancedStaticMeshComponent;
class UMaterialInterface;
class UStaticMesh;

UCLASS()
class LAST_OUT_API ALOScatter : public AActor
{
	GENERATED_BODY()

public:
	ALOScatter();
	virtual void OnConstruction(const FTransform& Transform) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Last Out") TObjectPtr<UHierarchicalInstancedStaticMeshComponent> Copies;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Last Out") TObjectPtr<UStaticMesh> Mesh;
	/** Optional, for every slot. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Last Out") TObjectPtr<UMaterialInterface> Material;
	/** World space. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Last Out") TArray<FTransform> Items;
	/** Not drawn beyond this. 0 = always drawn. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Last Out") float DrawDistance = 6000.f;
};