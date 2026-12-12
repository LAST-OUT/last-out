#include "World/LOWater.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PhysicsVolume.h"
#include "Core/LOTypes.h"
#include "Materials/MaterialInterface.h"

ULOWaterSubsystem* ULOWaterSubsystem::Get(const UObject* WorldContext)
{
	const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	return World ? World->GetSubsystem<ULOWaterSubsystem>() : nullptr;
}

bool ULOWaterSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void ULOWaterSubsystem::Gather() const
{
	if (bGathered)
	{
		return;
	}
	bGathered = true;
	// Tools/lo_bay.py and lo_islands.py lay the sea as flat boxes with the sea material (M_LO_Sea, MI_LO_SeaDeep).
	for (TActorIterator<AStaticMeshActor> It(GetWorld()); It; ++It)
	{
		const UStaticMeshComponent* Mesh = It->GetStaticMeshComponent();
		const UMaterialInterface* Material = Mesh ? Mesh->GetMaterial(0) : nullptr;
		if (Material && (Material->GetName().StartsWith(TEXT("M_LO_Sea")) || Material->GetName().StartsWith(TEXT("MI_LO_Sea"))))
		{
			Seas.Add(Mesh->Bounds.GetBox());
		}
	}
	UE_LOG(LogLastOut, Log, TEXT("Water: %d sea surfaces"), Seas.Num());
}

int32 ULOWaterSubsystem::CountSeas() const
{
	Gather();
	return Seas.Num();
}

bool ULOWaterSubsystem::SurfaceAt(const FVector& Point, float& OutSurface) const
{
	Gather();
	for (const FBox& Sea : Seas)
	{
		const float Surface = Sea.Max.Z;
		if (Point.Z < Surface && Point.X > Sea.Min.X && Point.X < Sea.Max.X && Point.Y > Sea.Min.Y && Point.Y < Sea.Max.Y)
		{
			// The sea plane runs on under the land; only open water counts.
			FCollisionQueryParams Params(SCENE_QUERY_STAT(LOWater), false);
			if (GetWorld()->LineTraceTestByObjectType(Point, FVector(Point.X, Point.Y, Surface + 5.f), FCollisionObjectQueryParams(ECC_WorldStatic), Params))
			{
				return false;
			}
			OutSurface = Surface;
			return true;
		}
	}
	return false;
}

APhysicsVolume* ULOWaterSubsystem::GetWaterVolume() const
{
	if (!Water.IsValid())
	{
		FActorSpawnParameters Spawn;
		Spawn.ObjectFlags |= RF_Transient;
		Spawn.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		APhysicsVolume* Volume = GetWorld()->SpawnActor<APhysicsVolume>(FVector(0, 0, -1.0e6), FRotator::ZeroRotator, Spawn);
		Volume->bWaterVolume = true;
		Volume->FluidFriction = 0.3f;
		Volume->TerminalVelocity = 600.f;
		Volume->SetActorEnableCollision(false);
		Water = Volume;
	}
	return Water.Get();
}
