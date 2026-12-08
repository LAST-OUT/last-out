#include "World/LOScatter.h"

#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Engine/CollisionProfile.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"

ALOScatter::ALOScatter()
{
	Copies = CreateDefaultSubobject<UHierarchicalInstancedStaticMeshComponent>(TEXT("Copies"));
	RootComponent = Copies;
	Copies->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Copies->SetCanEverAffectNavigation(false);
}

void ALOScatter::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	if (bCollide)
	{
		Copies->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
		Copies->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	}
	else
	{
		Copies->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}
	Copies->SetStaticMesh(Mesh);
	for (int32 Slot = 0; Material && Mesh && Slot < Mesh->GetStaticMaterials().Num(); ++Slot)
	{
		Copies->SetMaterial(Slot, Material);
	}
	Copies->SetCullDistances(int32(DrawDistance * 0.8f), int32(DrawDistance));
	if (Copies->GetInstanceCount() != Items.Num())
	{
		Copies->ClearInstances();
		Copies->AddInstances(Items, false, true);
	}
}