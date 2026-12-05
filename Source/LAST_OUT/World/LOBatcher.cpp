#include "World/LOBatcher.h"

#include "Components/InstancedStaticMeshComponent.h"
#include "Core/LOTypes.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Components/LocalLightComponent.h"
#include "Engine/World.h"
#include "Scalability.h"
#include "UObject/UObjectIterator.h"
#include "EngineUtils.h"
#include "Materials/Material.h"
#include "Materials/MaterialInterface.h"

bool ULOBatcher::ShouldCreateSubsystem(UObject* Outer) const
{
	const UWorld* World = Cast<UWorld>(Outer);
	return World && World->IsGameWorld() && Super::ShouldCreateSubsystem(Outer);
}

namespace
{
	struct FBatchKey
	{
		UStaticMesh* Mesh = nullptr;
		UMaterialInterface* Material = nullptr;
		bool bShadow = true;
		FIntPoint Cell;

		bool operator==(const FBatchKey& O) const { return Mesh == O.Mesh && Material == O.Material && bShadow == O.bShadow && Cell == O.Cell; }
		friend uint32 GetTypeHash(const FBatchKey& K)
		{
			return HashCombine(HashCombine(GetTypeHash(K.Mesh), GetTypeHash(K.Material)), HashCombine(GetTypeHash(K.Cell), uint32(K.bShadow)));
		}
	};
}

void ULOBatcher::OnWorldBeginPlay(UWorld& World)
{
	Super::OnWorldBeginPlay(World);
	if (World.GetNetMode() == NM_DedicatedServer || FParse::Param(FCommandLine::Get(), TEXT("LONoBatch")))
	{
		return;
	}
	const double Start = FPlatformTime::Seconds();
	// Only plain set dressing: static, untagged, one material slot, nothing attached, visible in game.
	TArray<UStaticMeshComponent*> Candidates;
	TMap<UStaticMesh*, int32> Uses;
	for (TActorIterator<AStaticMeshActor> It(&World); It; ++It)
	{
		UStaticMeshComponent* Mesh = It->GetStaticMeshComponent();
		if (!Mesh || !Mesh->GetStaticMesh() || It->Tags.Num() > 0 || It->IsHidden() || It->GetAttachParentActor()
			|| Mesh->Mobility != EComponentMobility::Static || !Mesh->IsVisible() || Mesh->bHiddenInGame || Mesh->GetNumMaterials() != 1)
		{
			continue;
		}
		// A material not marked for instancing would draw as the default grey in a batch.
		const UMaterialInterface* Material = Mesh->GetMaterial(0);
		const UMaterial* Base = Material ? Material->GetMaterial() : nullptr;
		if (Base && !Base->GetUsageByFlag(MATUSAGE_InstancedStaticMeshes))
		{
			continue;
		}
		Candidates.Add(Mesh);
		++Uses.FindOrAdd(Mesh->GetStaticMesh());
	}

	TMap<FBatchKey, TArray<UStaticMeshComponent*>> Groups;
	for (UStaticMeshComponent* Mesh : Candidates)
	{
		if (Uses[Mesh->GetStaticMesh()] < MinRepeats)
		{
			continue;
		}
		const FVector At = Mesh->GetComponentLocation();
		FBatchKey Key;
		Key.Mesh = Mesh->GetStaticMesh();
		Key.Material = Mesh->GetMaterial(0);
		Key.bShadow = Mesh->CastShadow;
		Key.Cell = FIntPoint(FMath::FloorToInt32(At.X / CellSize), FMath::FloorToInt32(At.Y / CellSize));
		Groups.FindOrAdd(Key).Add(Mesh);
	}

	int32 Moved = 0;
	FActorSpawnParameters Params;
	Params.ObjectFlags = RF_Transient;
	AActor* Holder = World.SpawnActor<AActor>(Params);
	USceneComponent* Root = NewObject<USceneComponent>(Holder);
	Holder->SetRootComponent(Root);
	Root->SetMobility(EComponentMobility::Static);
	Root->RegisterComponent();
	for (TPair<FBatchKey, TArray<UStaticMeshComponent*>>& Group : Groups)
	{
		if (Group.Value.Num() < 2)
		{
			continue;
		}
		UInstancedStaticMeshComponent* Batch = NewObject<UInstancedStaticMeshComponent>(Holder);
		Batch->SetMobility(EComponentMobility::Static);
		Batch->SetupAttachment(Root);
		Batch->SetStaticMesh(Group.Key.Mesh);
		Batch->SetMaterial(0, Group.Key.Material);
		Batch->SetCastShadow(Group.Key.bShadow);
		// The originals keep the collision.
		Batch->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Batch->SetCanEverAffectNavigation(false);
		TArray<FTransform> Transforms;
		Transforms.Reserve(Group.Value.Num());
		for (UStaticMeshComponent* Mesh : Group.Value)
		{
			Transforms.Add(Mesh->GetComponentTransform());
		}
		Batch->AddInstances(Transforms, false, true);
		Batch->RegisterComponent();
		Holder->AddInstanceComponent(Batch);
		for (UStaticMeshComponent* Mesh : Group.Value)
		{
			Mesh->SetVisibility(false);
		}
		Moved += Group.Value.Num();
	}
	// Shadows from lamps redraw everything near them six times over (about a third of the draws downtown).
	// Kept at Epic shadow quality and above, or with -LOLampShadows.
	int32 Unshadowed = 0;
	if (!FParse::Param(FCommandLine::Get(), TEXT("LOLampShadows")) && Scalability::GetQualityLevels().ShadowQuality < 3)
	{
		for (TObjectIterator<ULocalLightComponent> It; It; ++It)
		{
			if (It->GetWorld() == &World && It->CastShadows)
			{
				It->SetCastShadows(false);
				++Unshadowed;
			}
		}
	}
	UE_LOG(LogLastOut, Display, TEXT("BATCH %d blocks drawn by %d instanced batches, %d lamp shadows off (%.0f ms)"), Moved, Holder->GetInstanceComponents().Num(), Unshadowed, (FPlatformTime::Seconds() - Start) * 1000.0);
}
