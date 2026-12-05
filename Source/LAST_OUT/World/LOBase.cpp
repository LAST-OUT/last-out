#include "World/LOBase.h"

#include "Components/BoxComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/GameInstance.h"
#include "Engine/StaticMesh.h"
#include "EngineUtils.h"
#include "Game/LOGameMode.h"
#include "HAL/FileManager.h"
#include "JsonObjectConverter.h"
#include "Materials/MaterialInterface.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Net/LOStateClient.h"
#include "Net/UnrealNetwork.h"
#include "Player/LOCharacter.h"
#include "Player/LOPlayerController.h"
#include "Player/LOPlayerState.h"
#include "Profile/LOSocial.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"

#define LOCTEXT_NAMESPACE "LastOut"

static ULOWorldSubsystem* GetWorldStore(const AActor* Actor)
{
	return Actor->GetGameInstance() ? Actor->GetGameInstance()->GetSubsystem<ULOWorldSubsystem>() : nullptr;
}

static const FLOSocialData& GetSocial(const AActor* Actor)
{
	return Actor->GetGameInstance()->GetSubsystem<ULOSocialSubsystem>()->Get();
}

// ---------------------------------------------------------------- Rules

bool LOBase::CanUse(const FLOPlotData& Plot, const FString& Key, const FLOSocialData& Social)
{
	return !Plot.OwnerKey.IsEmpty() && (Plot.OwnerKey == Key || (Plot.bShared && LOSocial::AreAllied(Social, Plot.OwnerKey, Key)));
}

bool LOBase::CanManage(const FLOPlotData& Plot, const FString& Key, const FLOSocialData& Social)
{
	const FLOClan* Clan = Plot.OwnerKey.IsEmpty() ? nullptr : Social.FindClan(Plot.OwnerKey);
	return !Plot.OwnerKey.IsEmpty() && (Plot.OwnerKey == Key || (Clan && Plot.bShared && Clan->IsAdmin(Key)));
}

FIntPoint LOBase::StorageSize(int32 Level) { return FIntPoint(10, 3 + 2 * FMath::Clamp(Level, 1, 3)); }

FIntPoint LOBase::StorageSize(const FLOPlotData& Plot) { return StorageSize(Plot.StorageLevel) + FIntPoint(0, LOPlan::ExtraRows(Plot.Plan)); }

int32 LOBase::JobSlots(const FLOPlotData& Plot) { return Plot.WorkshopLevel * 2 + (Plot.WorkshopLevel > 0 ? LOPlan::ExtraJobs(Plot.Plan) : 0); }

FString LOBase::CanPull(const FLOPlotData& Plot, int32 Slot)
{
	if (!Plot.Plan.IsValidIndex(Slot))
	{
		return TEXT("Nothing in that slot.");
	}
	FLOPlotData After = Plot;
	After.Plan.RemoveAt(Slot);
	const FIntPoint Size = StorageSize(After);
	for (const FLOItemInstance& Item : Plot.Storage)
	{
		const FIntPoint Foot = FLOInventoryData::GetFootprint(Item);
		if (Item.Pos.Y + Foot.Y > Size.Y)
		{
			return TEXT("Clear the bottom rows of the storage first.");
		}
	}
	if (Plot.Jobs.Num() > JobSlots(After))
	{
		return TEXT("Let the workshop jobs finish first.");
	}
	return FString();
}

// ---------------------------------------------------------------- House Plan

int32 LOPlan::Slots(int32 Tier, ELOPlanSlot Slot)
{
	const int32 T = FMath::Clamp(Tier, 1, 3);
	return Slot == ELOPlanSlot::Container ? T * 2 : T;
}

const TArray<FLOPlanCrate>& LOPlan::Crates()
{
	static const TArray<FLOPlanCrate> All = {
		{ TEXT("PlanWorkbench"), ELOPlanSlot::Furniture, 0, 0, 1.25f, true },
		{ TEXT("PlanToolWall"), ELOPlanSlot::Furniture, 0, 2, 1.f, true },
		{ TEXT("PlanAmmoCans"), ELOPlanSlot::Container, 1 },
		{ TEXT("PlanWallLocker"), ELOPlanSlot::Container, 2 },
		{ TEXT("PlanWeaponSafe"), ELOPlanSlot::Container, 3 },
		{ TEXT("PlanCargoRack"), ELOPlanSlot::Rack, 2 },
	};
	return All;
}

const FLOPlanCrate* LOPlan::Find(FName ItemId) { return Crates().FindByPredicate([ItemId](const FLOPlanCrate& C) { return C.Id == ItemId; }); }

int32 LOPlan::Count(const TArray<FName>& Plan, ELOPlanSlot Slot)
{
	int32 N = 0;
	for (const FName& Id : Plan)
	{
		const FLOPlanCrate* Crate = Find(Id);
		N += Crate && Crate->Slot == Slot ? 1 : 0;
	}
	return N;
}

FString LOPlan::CanFit(const TArray<FName>& Plan, FName ItemId, int32 Tier)
{
	const FLOPlanCrate* Crate = Find(ItemId);
	if (!Crate)
	{
		return TEXT("That does not go in a House Plan.");
	}
	if (Count(Plan, Crate->Slot) >= Slots(Tier, Crate->Slot))
	{
		return TEXT("No free slot for that. A bigger house has more.");
	}
	if (Crate->bUnique && Plan.Contains(ItemId))
	{
		return TEXT("This house already has one.");
	}
	return FString();
}

int32 LOPlan::ExtraRows(const TArray<FName>& Plan)
{
	int32 N = 0;
	for (const FName& Id : Plan)
	{
		const FLOPlanCrate* Crate = Find(Id);
		N += Crate ? Crate->Rows : 0;
	}
	return N;
}

int32 LOPlan::ExtraJobs(const TArray<FName>& Plan)
{
	int32 N = 0;
	for (const FName& Id : Plan)
	{
		const FLOPlanCrate* Crate = Find(Id);
		N += Crate ? Crate->Jobs : 0;
	}
	return N;
}

float LOPlan::Speed(const TArray<FName>& Plan)
{
	float S = 1.f;
	for (const FName& Id : Plan)
	{
		const FLOPlanCrate* Crate = Find(Id);
		S *= Crate ? Crate->Speed : 1.f;
	}
	return S;
}

FText LOPlan::SlotName(ELOPlanSlot Slot)
{
	return Slot == ELOPlanSlot::Furniture ? LOCTEXT("PlanFurniture", "FURNITURE") : Slot == ELOPlanSlot::Container ? LOCTEXT("PlanContainers", "CONTAINERS") : LOCTEXT("PlanRacks", "RACKS");
}

FText LOPlan::Describe(FName ItemId)
{
	const FLOPlanCrate* Crate = Find(ItemId);
	if (!Crate)
	{
		return FText::GetEmpty();
	}
	if (Crate->Speed > 1.f)
	{
		return FText::Format(LOCTEXT("PlanSpeed", "Workshop jobs {0}% faster"), FMath::RoundToInt((Crate->Speed - 1.f) * 100.f));
	}
	if (Crate->Jobs > 0)
	{
		return FText::Format(LOCTEXT("PlanJobs", "+{0} workshop jobs at once"), Crate->Jobs);
	}
	return FText::Format(LOCTEXT("PlanRows", "+{0} storage rows"), Crate->Rows);
}

bool LOBase::StartJob(FLOPlotData& Plot, FName RecipeId, const FDateTime& Now, FString& OutError, float ExtraSpeed)
{
	const FLORecipe* Recipe = ULOGameSettings::FindRecipe(RecipeId);
	if (!Recipe || Plot.WorkshopLevel < Recipe->WorkshopLevel || Plot.WorkshopLevel < 1)
	{
		OutError = TEXT("The workshop is not good enough for that.");
		return false;
	}
	if (Plot.Jobs.Num() >= JobSlots(Plot))
	{
		OutError = TEXT("The workshop is busy.");
		return false;
	}
	FLOInventoryData Storage;
	Storage.Items = Plot.Storage;
	for (const FLOLootEntry& Input : Recipe->Inputs)
	{
		if (!Storage.Consume(Input.ItemId, Input.MinQuantity))
		{
			OutError = TEXT("The storage is missing materials for that.");
			return false;
		}
	}
	Plot.Storage = MoveTemp(Storage.Items);
	FLOJob& Job = Plot.Jobs.AddDefaulted_GetRef();
	Job.RecipeId = RecipeId;
	// Every workshop level above what the recipe needs works 35% faster. Slots grow with the level too (2 per level).
	const float Speed = (1.f + 0.35f * FMath::Max(0, Plot.WorkshopLevel - Recipe->WorkshopLevel)) * FMath::Max(1.f, ExtraSpeed) * LOPlan::Speed(Plot.Plan);
	Job.Done = Now + FTimespan::FromSeconds(Recipe->Seconds / Speed);
	return true;
}

bool LOBase::FinishJobs(FLOPlotData& Plot, const FDateTime& Now)
{
	bool bChanged = false;
	for (int32 Index = Plot.Jobs.Num() - 1; Index >= 0; --Index)
	{
		const FLORecipe* Recipe = ULOGameSettings::FindRecipe(Plot.Jobs[Index].RecipeId);
		if (Plot.Jobs[Index].Done > Now)
		{
			continue;
		}
		if (Recipe)
		{
			FLOInventoryData Storage;
			Storage.Items = Plot.Storage;
			Storage.Size = StorageSize(Plot);
			FLOItemInstance Made = FLOItemInstance::Make(Recipe->OutputId, Recipe->OutputQuantity, false);
			Made.ExtractionId = FGuid::NewGuid(); // Marks it as lawful. Re-stamped for whoever takes it.
			if (!Storage.TryAdd(Made))
			{
				continue;
			}
			for (const FLOLootEntry& Extra : Recipe->Extras)
			{
				if (FMath::FRand() <= Extra.Chance)
				{
					FLOItemInstance Bonus = FLOItemInstance::Make(Extra.ItemId, FMath::RandRange(Extra.MinQuantity, FMath::Max(Extra.MinQuantity, Extra.MaxQuantity)), false);
					Bonus.ExtractionId = FGuid::NewGuid();
					Storage.TryAdd(Bonus); // What does not fit is lost; keep the storage clear before cracking.
				}
			}
			Plot.Storage = MoveTemp(Storage.Items);
		}
		Plot.Jobs.RemoveAt(Index);
		bChanged = true;
	}
	return bChanged;
}

int64 LOBase::TerritoryIncome(const FLOTerritoryData& Data, int32 PerHour, const FDateTime& Now)
{
	// At most one day builds up, so holding a place still means visiting it.
	return Data.LastCollect.GetTicks() == 0 ? 0 : FMath::FloorToInt64(FMath::Clamp((Now - Data.LastCollect).GetTotalHours(), 0.0, 24.0) * PerHour);
}

// ---------------------------------------------------------------- Store

FString ULOWorldSubsystem::GetPath() const
{
	return FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("LastOut"), TEXT("Worlds"), WorldName + TEXT(".json"));
}

bool ULOWorldSubsystem::Open(const FString& InWorldName)
{
	WorldName = InWorldName;
	Data = FLOWorldData();
	bOpen = false;
	if (LOState::IsRemote())
	{
		// Property lives at the State, so every copy of every place sees the same owners.
		FString Text, Error;
		if (!LOState::GetDoc(TEXT("world/") + WorldName, Text, RemoteRev, Error) || (!Text.IsEmpty() && !FJsonObjectConverter::JsonObjectStringToUStruct(Text, &Data)))
		{
			UE_LOG(LogLastOut, Error, TEXT("World %s unavailable from the State. Property is closed."), *WorldName);
			return false;
		}
	}
	else if (IFileManager::Get().FileExists(*GetPath()))
	{
		FString Text;
		if (!FFileHelper::LoadFileToString(Text, *GetPath()) || !FJsonObjectConverter::JsonObjectStringToUStruct(Text, &Data))
		{
			UE_LOG(LogLastOut, Error, TEXT("Unreadable world: %s. Property is closed."), *GetPath());
			return false;
		}
	}
	bOpen = true;
	UE_LOG(LogLastOut, Log, TEXT("WORLD %s open, %d plots saved"), *WorldName, Data.Plots.Num());
	return true;
}

bool ULOWorldSubsystem::Change(TFunctionRef<bool(FLOWorldData&)> Mutate, FString& OutError)
{
	if (!bOpen)
	{
		OutError = TEXT("Property records are unavailable.");
		return false;
	}
	FLOWorldData Next = Data;
	if (!Mutate(Next))
	{
		return false;
	}
	FString Text;
	if (LOState::IsRemote())
	{
		int64 NewRev = 0;
		bool bConflict = false;
		if (!FJsonObjectConverter::UStructToJsonObjectString(Next, Text) || !LOState::PutDoc(TEXT("world/") + WorldName, Text, RemoteRev, NewRev, bConflict, OutError))
		{
			if (bConflict)
			{
				// Another copy wrote first: take its version so the next try starts from the truth.
				UE_LOG(LogLastOut, Warning, TEXT("World %s changed elsewhere; reloading"), *WorldName);
				Open(WorldName);
			}
			OutError = TEXT("Property records are unavailable.");
			return false;
		}
		RemoteRev = NewRev;
		Data = MoveTemp(Next);
		return true;
	}
	const FString Temp = GetPath() + TEXT(".") + FGuid::NewGuid().ToString() + TEXT(".tmp");
	if (!FJsonObjectConverter::UStructToJsonObjectString(Next, Text) ||
		!FFileHelper::SaveStringToFile(Text, *Temp, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM) ||
		!IFileManager::Get().Move(*GetPath(), *Temp, true, true))
	{
		IFileManager::Get().Delete(*Temp, false, true, true);
		OutError = TEXT("Property records are unavailable.");
		return false;
	}
	Data = MoveTemp(Next);
	return true;
}

// ---------------------------------------------------------------- Plot

ALOPlot::ALOPlot()
{
	bAlwaysRelevant = true;
	Mesh->SetRelativeScale3D(FVector(0.3f, 1.f, 1.f));
	SetArtName(TEXT("SM_LO_PlotPost"));
	Sign->SetText(LOCTEXT("SignPlot", "PLOT"));
	StatusLight->SetLightColor(FLinearColor(0.5f, 0.9f, 1.f));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
	Building = CreateDefaultSubobject<USceneComponent>(TEXT("Building"));
	Building->SetupAttachment(Mesh);
	Building->SetUsingAbsoluteScale(true);
	// Building centre is 900 behind the post; the doorway faces the post. Z 0 is the ground.
	Building->SetRelativeLocation(FVector(-3000.f, 0, -50.f));
	auto Wall = [&](const TCHAR* Name, FVector Location, FVector Size, const TCHAR* Material) -> UStaticMeshComponent*
	{
		UStaticMeshComponent* Part = CreateDefaultSubobject<UStaticMeshComponent>(Name);
		Part->SetupAttachment(Building);
		Part->SetStaticMesh(Cube.Object);
		Part->SetRelativeLocation(Location);
		Part->SetRelativeScale3D(Size / 100.f);
		ConstructorHelpers::FObjectFinder<UMaterialInterface> Found(Material);
		Part->SetMaterial(0, Found.Object);
		return Part;
	};
	const TCHAR* Concrete = TEXT("/Game/LastOut/Materials/MI_LO_Concrete.MI_LO_Concrete");
	const TCHAR* Steel = TEXT("/Game/LastOut/Materials/MI_LO_Steel.MI_LO_Steel");
	// Outside: painted corrugated siding like a trailer home (owner's screenshots), not bare concrete.
	const TCHAR* Siding = TEXT("/Game/LastOut/Materials/MI_LO_P_Siding.MI_LO_P_Siding");
	Wall(TEXT("Floor"), FVector(0, 0, 4), FVector(1200, 1000, 8), Concrete);
	Wall(TEXT("Back"), FVector(-590, 0, 160), FVector(20, 1000, 320), Siding);
	// Side walls with a window opening (building x 200..400, 1.1 to 2.3 m up); ALOHouseWindow fills it.
	for (int32 S = -1; S <= 1; S += 2)
	{
		const TCHAR* Names[] = { S < 0 ? TEXT("LeftA") : TEXT("RightA"), S < 0 ? TEXT("LeftB") : TEXT("RightB"), S < 0 ? TEXT("LeftSill") : TEXT("RightSill"), S < 0 ? TEXT("LeftHead") : TEXT("RightHead") };
		Wall(Names[0], FVector(-200, S * 490, 160), FVector(800, 20, 320), Siding);
		Wall(Names[1], FVector(500, S * 490, 160), FVector(200, 20, 320), Siding);
		Wall(Names[2], FVector(300, S * 490, 55), FVector(200, 20, 110), Siding);
		Wall(Names[3], FVector(300, S * 490, 275), FVector(200, 20, 90), Siding);
	}
	Wall(TEXT("FrontL"), FVector(590, -300, 160), FVector(20, 400, 320), Siding);
	Wall(TEXT("FrontR"), FVector(590, 300, 160), FVector(20, 400, 320), Siding);
	Wall(TEXT("FrontTop"), FVector(590, 0, 290), FVector(20, 200, 60), Siding);
	Wall(TEXT("Roof"), FVector(0, 0, 330), FVector(1260, 1060, 20), Siding);
	Wall(TEXT("Beam"), FVector(0, 0, 305), FVector(1180, 24, 30), Steel);
	// Inside (owner's screenshots): warm wallpaper over a honey wood skirting, a wood floor, a red rug. Thin linings
	// on the room side of each wall piece, so the outside stays concrete and the window openings stay open.
	const TCHAR* Paper = TEXT("/Game/LastOut/Materials/MI_LO_P_Wallpaper.MI_LO_P_Wallpaper");
	const TCHAR* Wood = TEXT("/Game/LastOut/Materials/MI_LO_P_WarmWood.MI_LO_P_WarmWood");
	const TCHAR* Rug = TEXT("/Game/LastOut/Materials/MI_LO_P_ClothWine.MI_LO_P_ClothWine");
	auto Lining = [&](const TCHAR* Name, FVector Location, FVector Size, FVector Inward)
	{
		// Wall pieces are 20 thick: the lining sits on the room face, 2 thick, with a skirting board at the bottom.
		const FVector Face = Location + Inward * 11.f;
		const FVector Thin = FVector(Inward.X != 0.f ? 2.f : Size.X, Inward.Y != 0.f ? 2.f : Size.Y, Size.Z);
		const float Bottom = Location.Z - Size.Z / 2.f;
		const float Skirt = FMath::Clamp(18.f - (Bottom - 8.f), 0.f, Size.Z);
		Wall(*FString::Printf(TEXT("%sPaper"), Name), FVector(Face.X, Face.Y, Location.Z + Skirt / 2.f), FVector(Thin.X, Thin.Y, Size.Z - Skirt), Paper);
		if (Skirt > 0.f)
		{
			Wall(*FString::Printf(TEXT("%sSkirt"), Name), FVector(Face.X + Inward.X, Face.Y + Inward.Y, Bottom + Skirt / 2.f),
				FVector(Inward.X != 0.f ? 4.f : Size.X, Inward.Y != 0.f ? 4.f : Size.Y, Skirt), Wood);
		}
	};
	Lining(TEXT("Back"), FVector(-590, 0, 165), FVector(20, 960, 310), FVector(1, 0, 0));
	for (int32 S = -1; S <= 1; S += 2)
	{
		const FVector In(0, -S, 0);
		const TCHAR* Names[] = { S < 0 ? TEXT("LeftA") : TEXT("RightA"), S < 0 ? TEXT("LeftB") : TEXT("RightB"), S < 0 ? TEXT("LeftSill") : TEXT("RightSill"), S < 0 ? TEXT("LeftHead") : TEXT("RightHead") };
		Lining(Names[0], FVector(-190, S * 490, 165), FVector(780, 20, 310), In);
		Lining(Names[1], FVector(490, S * 490, 165), FVector(180, 20, 310), In);
		Lining(Names[2], FVector(300, S * 490, 60), FVector(200, 20, 100), In);
		Lining(Names[3], FVector(300, S * 490, 275), FVector(200, 20, 90), In);
	}
	Lining(TEXT("FrontL"), FVector(590, -290, 165), FVector(20, 380, 310), FVector(-1, 0, 0));
	Lining(TEXT("FrontR"), FVector(590, 290, 165), FVector(20, 380, 310), FVector(-1, 0, 0));
	const TCHAR* Boards = TEXT("/Game/LastOut/Materials/MI_LO_P_FloorBoards.MI_LO_P_FloorBoards");
	for (UStaticMeshComponent* Inside : { Wall(TEXT("WoodFloor"), FVector(0, 0, 9), FVector(1158, 958, 2), Boards),
		Wall(TEXT("Rug"), FVector(-150, 0, 10.6), FVector(360, 240, 1.2), Rug), Wall(TEXT("Ceiling"), FVector(0, 0, 318), FVector(1158, 958, 4), Boards) })
	{
		Inside->SetReceivesDecals(false);  // the yard's ground cracks must not show on the floor
	}
	RoomLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("RoomLight"));
	RoomLight->SetupAttachment(Building);
	RoomLight->SetRelativeLocation(FVector(-100, 0, 270));
	RoomLight->SetIntensity(9000.f);  // the weathered concrete is darker than the old flat colour
	RoomLight->SetAttenuationRadius(1300.f);
	RoomLight->SetLightColor(FLinearColor(1.f, 0.82f, 0.6f));
	RoomLight->SetCastShadows(false);
}

FTransform ALOPlot::PlanSpot(ELOPlanSlot Slot, int32 Index)
{
	// The room runs from the back wall (x -1480) to the door wall (x -320), side walls at y +-480; windows at x -700..-500.
	switch (Slot)
	{
	case ELOPlanSlot::Furniture:
		return FTransform(FRotator(0, -90, 0), FVector(-1270.f + 200.f * Index, 440.f, 0.f));
	case ELOPlanSlot::Container:
		return Index < 4 ? FTransform(FRotator(0, 90, 0), FVector(-1250.f + 130.f * Index, -440.f, 0.f))
			: FTransform(FRotator(0, 180, 0), FVector(-365.f, -400.f + 130.f * (Index - 4), 0.f));
	default:
		return Index == 0 ? FTransform(FRotator(0, 180, 0), FVector(-365.f, 240.f, 0.f))
			: Index == 1 ? FTransform(FRotator(0, -90, 0), FVector(-420.f, 440.f, 0.f))
			: FTransform(FRotator(0, 0, 0), FVector(-1180.f, 20.f, 0.f));
	}
}

void ALOPlot::RefreshFence()
{
	const int32 Level = OwnerName.IsEmpty() ? 0 : FenceLevel;
	if (Level == ShownFence)
	{
		return;
	}
	ShownFence = Level;
	for (UPrimitiveComponent* Old : FenceParts)
	{
		if (Old)
		{
			Old->DestroyComponent();
		}
	}
	FenceParts.Reset();
	if (Level <= 0)
	{
		return;
	}
	// Around the yard pad (plot local x -1560..-120, y +-745), with a gate in front of the door.
	const FTransform Base(GetActorRotation(), GetActorLocation() - FVector(0, 0, 50));
	const float Back = -1560.f, Front = -120.f, Side = 745.f, Gate = 210.f;
	const TPair<FVector2D, FVector2D> Runs[] = {
		{ FVector2D(Back, -Side), FVector2D(Back, Side) }, { FVector2D(Back, Side), FVector2D(Front, Side) }, { FVector2D(Back, -Side), FVector2D(Front, -Side) },
		{ FVector2D(Front, -Side), FVector2D(Front, -Gate) }, { FVector2D(Front, Gate), FVector2D(Front, Side) } };
	// Height that blocks, thickness, the look and how long one piece of it is.
	const float Height = Level == 1 ? 75.f : Level == 2 ? 95.f : 300.f;
	const float Thick = Level == 1 ? 60.f : Level == 2 ? 16.f : 30.f;
	const TCHAR* LookName = Level == 1 ? TEXT("SM_LO_FenceHesco") : Level == 2 ? TEXT("SM_LO_FenceBarb") : TEXT("SM_LO_FenceWall");
	const float Piece = Level == 1 ? 100.f : 200.f;
	UStaticMesh* Look = IsRunningDedicatedServer() ? nullptr : LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/LastOut/Meshes/%s.%s"), LookName, LookName));
	UInstancedStaticMeshComponent* Pieces = nullptr;
	if (Look)
	{
		Pieces = NewObject<UInstancedStaticMeshComponent>(this);
		Pieces->SetStaticMesh(Look);
		Pieces->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Pieces->SetMobility(EComponentMobility::Movable);
		Pieces->SetWorldTransform(Base);
		Pieces->RegisterComponent();
		FenceParts.Add(Pieces);
	}
	for (const TPair<FVector2D, FVector2D>& Run : Runs)
	{
		const FVector2D Along = Run.Value - Run.Key;
		const float Length = Along.Size();
		const FRotator Turn(0, FMath::RadiansToDegrees(FMath::Atan2(Along.Y, Along.X)), 0);
		const FVector Middle(((Run.Key + Run.Value) * 0.5f), 0.f);
		UBoxComponent* Block = NewObject<UBoxComponent>(this);
		Block->SetBoxExtent(FVector(Length * 0.5f, Thick * 0.5f, Height * 0.5f));
		Block->SetCollisionProfileName(TEXT("BlockAll"));
		if (Level == 2)
		{
			// Chain link: bullets and eyes go through.
			Block->SetCollisionResponseToChannel(ECC_Visibility, ECR_Ignore);
			Block->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
		}
		Block->SetWorldTransform(FTransform(Turn, FVector(Middle.X, Middle.Y, Height * 0.5f)) * Base);
		Block->RegisterComponent();
		FenceParts.Add(Block);
		if (Level == 2 && HasAuthority())
		{
			// The wire over the fence: anyone passing through it gets cut.
			UBoxComponent* Wire = NewObject<UBoxComponent>(this);
			Wire->SetBoxExtent(FVector(Length * 0.5f, 22.f, 70.f));
			Wire->SetCollisionProfileName(TEXT("OverlapAllDynamic"));
			Wire->SetGenerateOverlapEvents(true);
			Wire->SetWorldTransform(FTransform(Turn, FVector(Middle.X, Middle.Y, Height + 70.f)) * Base);
			Wire->OnComponentBeginOverlap.AddDynamic(this, &ALOPlot::OnWire);
			Wire->RegisterComponent();
			FenceParts.Add(Wire);
		}
		if (Pieces)
		{
			const int32 Count = FMath::Max(1, FMath::RoundToInt32(Length / Piece));
			for (int32 I = 0; I < Count; ++I)
			{
				const FVector2D At = Run.Key + Along * ((I + 0.5f) / Count);
				// Models run along their Y.
				Pieces->AddInstance(FTransform(Turn + FRotator(0, 90, 0), FVector(At, 0.f), FVector(1.f, Length / Count / Piece, 1.f)));
			}
		}
	}
}

void ALOPlot::OnWire(UPrimitiveComponent* Zone, AActor* Other, UPrimitiveComponent* OtherComp, int32 BodyIndex, bool bFromSweep, const FHitResult& Sweep)
{
	ALOCharacter* Victim = Cast<ALOCharacter>(Other);
	if (!HasAuthority() || !Victim || Victim->IsDead() || Victim->Vehicle)
	{
		return;
	}
	const double Now = GetWorld()->GetTimeSeconds();
	if (const double* Last = LastCut.Find(Victim); Last && Now - *Last < 1.0)
	{
		return;
	}
	LastCut.Add(Victim, Now);
	// Wire hurts but never kills.
	Victim->Heal(-FMath::Min(LOBase::WireDamage, Victim->Health - 1.f));
	if (ALOPlayerController* PC = Victim->GetController<ALOPlayerController>())
	{
		PC->ClientNotify(LOCTEXT("WireCut", "Barbed wire!"));
	}
	UE_LOG(LogLastOut, Log, TEXT("WIRE %s cut %s health=%.0f"), *PlotId.ToString(), *GetNameSafe(Victim->GetPlayerState()), Victim->Health);
}

void ALOPlot::RefreshPlanProps()
{
	if (IsRunningDedicatedServer())
	{
		return;
	}
	const TArray<FName> Wanted = OwnerName.IsEmpty() ? TArray<FName>() : Plan;
	if (Wanted == ShownPlan && PlanProps.Num() == Wanted.Num())
	{
		return;
	}
	ShownPlan = Wanted;
	for (UStaticMeshComponent* Old : PlanProps)
	{
		if (Old)
		{
			Old->DestroyComponent();
		}
	}
	PlanProps.Reset();
	const FTransform Base(GetActorRotation(), GetActorLocation() - FVector(0, 0, 50));
	int32 Used[3] = { 0, 0, 0 };
	for (const FName& Id : Wanted)
	{
		const FLOPlanCrate* Crate = LOPlan::Find(Id);
		UStaticMesh* Look = Crate ? LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/LastOut/Meshes/SM_LO_%s.SM_LO_%s"), *Id.ToString(), *Id.ToString())) : nullptr;
		if (!Look)
		{
			continue;
		}
		const FTransform Spot = PlanSpot(Crate->Slot, Used[uint8(Crate->Slot)]++) * Base;
		UStaticMeshComponent* Prop = NewObject<UStaticMeshComponent>(this);
		Prop->SetStaticMesh(Look);
		Prop->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Prop->SetMobility(EComponentMobility::Movable);
		Prop->SetWorldTransform(Spot);
		Prop->RegisterComponent();
		PlanProps.Add(Prop);
	}
}

void ALOPlot::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ALOPlot, PlotId);
	DOREPLIFETIME(ALOPlot, Tier);
	DOREPLIFETIME(ALOPlot, OwnerName);
	DOREPLIFETIME(ALOPlot, DoorLevel);
	DOREPLIFETIME(ALOPlot, Fuses);
	DOREPLIFETIME(ALOPlot, KeyBox);
	DOREPLIFETIME(ALOPlot, Plan);
	DOREPLIFETIME(ALOPlot, InfraMask);
	DOREPLIFETIME(ALOPlot, StorageLevel);
	DOREPLIFETIME(ALOPlot, WorkshopLevel);
	DOREPLIFETIME(ALOPlot, GarageLevel);
	DOREPLIFETIME(ALOPlot, LaunderLevel);
	DOREPLIFETIME(ALOPlot, FenceLevel);
	DOREPLIFETIME(ALOPlot, bShared);
	DOREPLIFETIME(ALOPlot, BreachedUntil);
}

void ALOPlot::BeginPlay()
{
	Super::BeginPlay();
	OnRep_Plot();
	if (HasAuthority())
	{
		Sync();
	}
}

void ALOPlot::Sync()
{
	ULOWorldSubsystem* Store = GetWorldStore(this);
	const FLOPlotData* Data = Store ? Store->FindPlot(PlotId) : nullptr;
	OwnerName = Data ? Data->OwnerKey : FString();
	DoorLevel = Data ? Data->DoorLevel : 0;
	StorageLevel = Data ? Data->StorageLevel : 0;
	WorkshopLevel = Data ? Data->WorkshopLevel : 0;
	GarageLevel = Data ? Data->GarageLevel : 0;
	LaunderLevel = Data ? Data->LaunderLevel : 0;
	FenceLevel = Data ? FMath::Clamp(Data->FenceLevel, 1, LOBase::FenceMax(Tier)) : 0;
	Fuses =Data ? Data->Fuses : TArray<FName>();
	KeyBox = Data ? Data->KeyBox : TArray<FName>();
	Plan = Data ? Data->Plan : TArray<FName>();
	bShared = !Data || Data->bShared;
	OnRep_Plot();
	ForceNetUpdate();

	// Stations exist exactly while their level is above zero.
	// The laundering desk comes with the house (the door), machines only make it faster.
	const TPair<ELOStationKind, int32> Wanted[] = { { ELOStationKind::Door, DoorLevel }, { ELOStationKind::Storage, StorageLevel }, { ELOStationKind::Workshop, WorkshopLevel }, { ELOStationKind::Garage, GarageLevel },
		{ ELOStationKind::Desk, DoorLevel }, { ELOStationKind::Wardrobe, DoorLevel }, { ELOStationKind::Board, DoorLevel }, { ELOStationKind::Plan, DoorLevel } };
	for (const TPair<ELOStationKind, int32>& Pair : Wanted)
	{
		ALOPlotStation* Found = nullptr;
		for (TActorIterator<ALOPlotStation> It(GetWorld()); It; ++It)
		{
			if (It->Plot == this && It->Kind == Pair.Key)
			{
				Found = *It;
			}
		}
		if (Pair.Value > 0 && !Found)
		{
			GetWorld()->SpawnActor<ALOPlotStation>()->Setup(this, Pair.Key);
		}
		else if (Pair.Value <= 0 && Found)
		{
			Found->Destroy();
		}
	}
	// Two sash windows come with the house.
	for (int32 S = -1; S <= 1; S += 2)
	{
		ALOHouseWindow* Found = nullptr;
		for (TActorIterator<ALOHouseWindow> It(GetWorld()); It; ++It)
		{
			if (It->Plot == this && It->Side == S)
			{
				Found = *It;
			}
		}
		if (DoorLevel > 0 && !Found)
		{
			GetWorld()->SpawnActor<ALOHouseWindow>()->Setup(this, S);
		}
		else if (DoorLevel <= 0 && Found)
		{
			Found->Destroy();
		}
	}
}

void ALOPlot::ShowBuiltForPreview()
{
	OwnerName = TEXT("PREVIEW");
	DoorLevel = GarageLevel = 1;
	FenceLevel = LOBase::FenceMax(Tier);
	OnRep_Plot();
	GetWorld()->SpawnActor<ALOPlotStation>()->Setup(this, ELOStationKind::Door);
	GetWorld()->SpawnActor<ALOPlotStation>()->Setup(this, ELOStationKind::Garage);
	for (const ELOStationKind Kind : { ELOStationKind::Plan, ELOStationKind::Storage, ELOStationKind::Workshop, ELOStationKind::Desk, ELOStationKind::Wardrobe, ELOStationKind::Board })
	{
		GetWorld()->SpawnActor<ALOPlotStation>()->Setup(this, Kind);
	}
	// A furnished room: the most this tier holds of each.
	Plan.Reset();
	const TCHAR* Pieces[] = { TEXT("PlanWorkbench"), TEXT("PlanToolWall"), TEXT("PlanWeaponSafe"), TEXT("PlanWallLocker"), TEXT("PlanAmmoCans"), TEXT("PlanWallLocker"), TEXT("PlanAmmoCans"), TEXT("PlanWeaponSafe"), TEXT("PlanCargoRack"), TEXT("PlanCargoRack"), TEXT("PlanCargoRack") };
	for (const TCHAR* Piece : Pieces)
	{
		if (LOPlan::CanFit(Plan, Piece, Tier).IsEmpty())
		{
			Plan.Add(Piece);
		}
	}
	RefreshPlanProps();
	for (const int32 S : {-1, 1})
	{
		ALOHouseWindow* Window = GetWorld()->SpawnActor<ALOHouseWindow>();
		Window->Setup(this, S);
		Window->bOpen = S > 0;  // one open, one shut (with its blinds down on a T2 or T3 house)
		Window->bBlinds = S < 0;
		Window->OnRep_Open();
	}
}

void ALOPlot::OnRep_Plot()
{
	const bool bBuilt = !OwnerName.IsEmpty();
	Building->SetVisibility(bBuilt, true);
	RefreshPlanProps();
	RefreshFence();
	TArray<USceneComponent*> Parts;
	Building->GetChildrenComponents(true, Parts);
	for (USceneComponent* Child : Parts)
	{
		UStaticMeshComponent* Part = Cast<UStaticMeshComponent>(Child);
		if (!Part)
		{
			continue;
		}
		Part->SetCollisionEnabled(bBuilt ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision);
	}
	// Signs do not exist on a dedicated server.
	if (!Sign || !StatusLight)
	{
		return;
	}
	Sign->SetText(bBuilt ? FText::FromString(OwnerName.ToUpper()) : FText::Format(LOCTEXT("PlotFree", "PLOT FOR SALE\n{0}"), FText::AsNumber(GetPrice())));
	StatusLight->SetLightColor(bBuilt ? FLinearColor(1.f, 0.75f, 0.4f) : FLinearColor(0.4f, 1.f, 0.6f));
}

int32 ALOPlot::GetPrice() const
{
	const TArray<int32>& Prices = ULOGameSettings::Get().PlotPrices;
	return Prices.IsValidIndex(Tier - 1) ? Prices[Tier - 1] : 500 * FMath::Max(1, Tier);
}

int32 ALOPlot::GetUpgradePrice(FName What) const
{
	auto Cost = [](int32 Level, int32 Max, int32 Step) { return Level >= Max ? 0 : Step * (Level + 1); };
	return What == TEXT("Door") ? Cost(DoorLevel, 3, 200) : What == TEXT("Storage") ? Cost(StorageLevel, 3, 150)
		: What == TEXT("Workshop") ? Cost(WorkshopLevel, 2, 300) : What == TEXT("Garage") ? Cost(GarageLevel, 1, 400)
		: What == TEXT("Launder") ? Cost(LaunderLevel, 3, 2500) : What == TEXT("Fence") ? (FenceLevel >= LOBase::FenceMax(Tier) || DoorLevel <= 0 ? 0 : 1500 * FenceLevel) : 0;
}

bool ALOPlot::IsBreached() const
{
	const AGameStateBase* GameState = GetWorld()->GetGameState();
	return GameState && BreachedUntil > GameState->GetServerWorldTimeSeconds();
}

FText ALOPlot::GetInteractPrompt(const ALOCharacter* User) const
{
	return OwnerName.IsEmpty() ? LOCTEXT("PlotLook", "Look at this plot") : LOCTEXT("PlotOpen", "Property post");
}

bool ALOPlot::CanInteract(const ALOCharacter* User, FText& OutReason) const
{
	const ALOPlayerState* PS = User ? User->GetPlayerState<ALOPlayerState>() : nullptr;
	OutReason = LOCTEXT("PlotCalm", "Not while you are masked or hot.");
	return PS && PS->IsProtectedSettler();
}

void ALOPlot::OnInteractCompleted(ALOCharacter* User)
{
	if (ALOPlayerController* PC = User->GetController<ALOPlayerController>())
	{
		GetWorld()->GetAuthGameMode<ALOGameMode>()->ViewPlot(PC, this);
		PC->ClientOpenPage(uint8(ELOMenuPage::Plot));
	}
}

// ---------------------------------------------------------------- Station

ALOPlotStation::ALOPlotStation()
{
	bAlwaysRelevant = true;
	StatusLight->SetIntensity(0.f);
	Panel = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Panel"));
	Panel->SetupAttachment(Mesh);
	Panel->SetUsingAbsoluteScale(true);
	Panel->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void ALOPlotStation::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ALOPlotStation, Kind);
	DOREPLIFETIME(ALOPlotStation, Plot);
	DOREPLIFETIME(ALOPlotStation, bOpen);
}

void ALOPlotStation::Setup(ALOPlot* InPlot, ELOStationKind InKind)
{
	Plot = InPlot;
	Kind = InKind;
	// Inside the room (x -1480..-320, side walls y +-480): wardrobe and board facing each other across the rug, laundering desk standing free in
	// the middle (the walls hold the plan slots and the windows must stay reachable), planning board on its castors
	// standing free beside the rug, well away from the storage rack (E picks whatever you face most, so stations
	// must not stand side by side). They used to sit outside the walls.
	const FVector Local = Kind == ELOStationKind::Door ? FVector(-310, 0, 140) : Kind == ELOStationKind::Storage ? FVector(-1380, 250, 60)
		: Kind == ELOStationKind::Workshop ? FVector(-1380, -220, 55) : Kind == ELOStationKind::Desk ? FVector(-790, 0, 45)
		: Kind == ELOStationKind::Wardrobe ? FVector(-1000, -250, 100) : Kind == ELOStationKind::Board ? FVector(-1000, 250, 110)
		: Kind == ELOStationKind::Plan ? FVector(-1474, 25, 185) : FVector(-900, 640, 60);
	const double Yaw = Kind == ELOStationKind::Garage || Kind == ELOStationKind::Wardrobe ? 90.0 : Kind == ELOStationKind::Board ? -90.0 : 0.0;
	const FTransform Base(InPlot->GetActorRotation(), InPlot->GetActorLocation() - FVector(0, 0, 50));
	SetActorLocationAndRotation(Base.TransformPosition(Local), Base.Rotator() + FRotator(0, Yaw, 0));
	SetReplicateMovement(true);
	OnRep_Station();
}

void ALOPlotStation::SetOpen(bool bNewOpen)
{
	GetWorldTimerManager().ClearTimer(CloseTimer);
	bOpen = bNewOpen;
	OnRep_Station();
	ForceNetUpdate();
	if (bOpen)
	{
		GetWorldTimerManager().SetTimer(CloseTimer, FTimerDelegate::CreateUObject(this, &ALOPlotStation::SetOpen, false), Plot && Plot->IsBreached() ? 300.f : 8.f, false);
	}
}

void ALOPlotStation::OnRep_Station()
{
	const FVector Size = Kind == ELOStationKind::Door ? FVector(0.14f, 2.f, 2.6f) : Kind == ELOStationKind::Storage ? FVector(0.8f, 1.6f, 1.f)
		: Kind == ELOStationKind::Workshop ? FVector(0.8f, 2.2f, 0.95f) : Kind == ELOStationKind::Desk ? FVector(0.75f, 1.5f, 0.8f)
		: Kind == ELOStationKind::Wardrobe ? FVector(0.6f, 1.2f, 2.f) : Kind == ELOStationKind::Board ? FVector(0.6f, 1.7f, 1.9f)
		: Kind == ELOStationKind::Plan ? FVector(0.12f, 1.3f, 0.95f) : FVector(0.3f, 0.8f, 1.2f);
	SetActorScale3D(Size);
	const bool bWood = Kind == ELOStationKind::Desk || Kind == ELOStationKind::Wardrobe || Kind == ELOStationKind::Board || Kind == ELOStationKind::Plan;
	const TCHAR* Look = Kind == ELOStationKind::Door ? TEXT("Steel") : Kind == ELOStationKind::Storage ? TEXT("FreightTeal") : Kind == ELOStationKind::Workshop ? TEXT("FreightOchre") : bWood ? TEXT("WarmWood") : TEXT("Blue");
	Mesh->SetMaterial(0, LoadObject<UMaterialInterface>(nullptr, *FString::Printf(TEXT("/Game/LastOut/Materials/MI_LO_%s.MI_LO_%s"), Look, Look)));
	if (Sign) Sign->SetText(Kind == ELOStationKind::Door ? FText::GetEmpty() : Kind == ELOStationKind::Storage ? LOCTEXT("SignStorage", "STORAGE") : Kind == ELOStationKind::Workshop ? LOCTEXT("SignWorkshop", "WORKSHOP")
		: Kind == ELOStationKind::Desk ? LOCTEXT("SignDesk", "LAUNDERING") : Kind == ELOStationKind::Wardrobe ? LOCTEXT("SignWardrobe", "WARDROBE") : Kind == ELOStationKind::Board ? FText::GetEmpty()
		: Kind == ELOStationKind::Plan ? LOCTEXT("SignPlan", "HOUSE PLAN") : LOCTEXT("SignGarage", "GARAGE"));
	SetArtName(Kind == ELOStationKind::Door ? TEXT("SM_LO_Door") : Kind == ELOStationKind::Storage ? TEXT("SM_LO_StorageRack") : Kind == ELOStationKind::Workshop ? TEXT("SM_LO_Workbench")
		: Kind == ELOStationKind::Desk ? TEXT("SM_LO_LaunderDesk") : Kind == ELOStationKind::Wardrobe ? TEXT("SM_LO_Closet") : Kind == ELOStationKind::Board ? TEXT("SM_LO_OpsBoard")
		: Kind == ELOStationKind::Plan ? TEXT("SM_LO_HousePlan") : TEXT("SM_LO_KeyBox"));
	ApplyArt();
	if (Kind == ELOStationKind::Door && !IsRunningDedicatedServer() && !Panel->GetStaticMesh())
	{
		// Placed in world space: the actor is scaled to the door, the box is not.
		static const FSoftObjectPath FuseBoxPath(TEXT("/Game/LastOut/Meshes/SM_LO_FuseBox.SM_LO_FuseBox"));
		if (UStaticMesh* Box = Cast<UStaticMesh>(FuseBoxPath.TryLoad()))
		{
			Panel->SetStaticMesh(Box);
			const FTransform Here(GetActorRotation(), GetActorLocation());
			Panel->SetWorldLocationAndRotation(Here.TransformPosition(FVector(14.f, 150.f, -10.f)), GetActorRotation());
		}
	}
	if (Kind == ELOStationKind::Door)
	{
		Mesh->SetVisibility(!bOpen && !Art->GetStaticMesh());
		Art->SetVisibility(!bOpen);
		Mesh->SetCollisionResponseToAllChannels(bOpen ? ECR_Ignore : ECR_Block);
	}
}

// ---------------------------------------------------------------- House window

ALOHouseWindow::ALOHouseWindow()
{
	bAlwaysRelevant = true;
	Sign->SetText(FText::GetEmpty());
	StatusLight->SetVisibility(false);
	// The root is the interaction shape around the opening; it never blocks. The glass does, while shut.
	Mesh->SetRelativeScale3D(FVector(2.f, 0.4f, 1.2f));
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Mesh->SetVisibility(false);
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> GlassLook(TEXT("/Game/LastOut/Materials/MI_LO_Glass.MI_LO_Glass"));
	Glass = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Glass"));
	Glass->SetupAttachment(Mesh);
	Glass->SetUsingAbsoluteScale(true);
	Glass->SetStaticMesh(Cube.Object);
	Glass->SetMaterial(0, GlassLook.Object);
	Glass->SetWorldScale3D(FVector(1.96f, 0.06f, 1.18f));
	Glass->SetCollisionProfileName(TEXT("BlockAll"));
	// Blinds: cream slats a hand behind the glass on the room side; rolled up into a strip under the head when up.
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> SlatLook(TEXT("/Game/LastOut/Materials/MI_LO_GlowShop.MI_LO_GlowShop"));
	BlindSlats = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Blinds"));
	BlindSlats->SetupAttachment(Mesh);
	BlindSlats->SetUsingAbsoluteScale(true);
	BlindSlats->SetStaticMesh(Cube.Object);
	BlindSlats->SetMaterial(0, SlatLook.Object);
	BlindSlats->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	BlindSlats->SetVisibility(false);
	SetArtName(TEXT("SM_LO_WindowFrame"));
}

void ALOHouseWindow::Destroyed()
{
	if (Cord && HasAuthority())
	{
		Cord->Destroy();
	}
	Super::Destroyed();
}

void ALOHouseWindow::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ALOHouseWindow, Plot);
	DOREPLIFETIME(ALOHouseWindow, Side);
	DOREPLIFETIME(ALOHouseWindow, bOpen);
	DOREPLIFETIME(ALOHouseWindow, bBlinds);
	DOREPLIFETIME(ALOHouseWindow, Cord);
}

void ALOHouseWindow::Setup(ALOPlot* InPlot, int32 InSide)
{
	Plot = InPlot;
	Side = InSide;
	const FTransform Base(InPlot->GetActorRotation(), InPlot->GetActorLocation() - FVector(0, 0, 50));
	SetActorLocationAndRotation(Base.TransformPosition(LocalSpot(InSide)), InPlot->GetActorRotation());
	SetReplicateMovement(true);
	OnRep_Open();
	if (InPlot->Tier >= BlindsTier && !Cord)
	{
		Cord = GetWorld()->SpawnActor<ALOWindowCord>();
		Cord->Setup(this);
	}
}

void ALOHouseWindow::OnRep_Open()
{
	// The sash slides up into the wall above; a strip of it still shows at the top of the opening.
	Glass->SetRelativeLocation(FVector(0, 0, bOpen ? 80.f : 0.f));
	Glass->SetCollisionEnabled(bOpen ? ECollisionEnabled::NoCollision : ECollisionEnabled::QueryAndPhysics);
	// Relative offsets are in the root's scaled space (2, 0.4, 1.2): 10 cm into the room, the strip 56 cm up.
	const bool bShowBlinds = Plot && Plot->Tier >= BlindsTier;
	BlindSlats->SetVisibility(bShowBlinds);
	BlindSlats->SetRelativeLocation(FVector(0, -Side * 10.f / 0.4f, bBlinds ? 0.f : 56.f / 1.2f));
	BlindSlats->SetWorldScale3D(FVector(1.96f, 0.02f, bBlinds ? 1.18f : 0.08f));
}

FText ALOHouseWindow::GetInteractPrompt(const ALOCharacter* User) const
{
	return bOpen ? LOCTEXT("WindowClose", "Window: close") : LOCTEXT("WindowOpen", "Window: open");
}

bool ALOHouseWindow::CanInteract(const ALOCharacter* User, FText& OutReason) const
{
	return CanWork(User, OutReason);
}

bool ALOHouseWindow::CanWork(const ALOCharacter* User, FText& OutReason) const
{
	const ALOPlayerState* PS = User ? User->GetPlayerState<ALOPlayerState>() : nullptr;
	if (!PS || !Plot || User->Vehicle)
	{
		return false;
	}
	// Only from inside: the user is on the room side of the wall.
	const FVector Local = GetActorTransform().InverseTransformPositionNoScale(User->GetActorLocation());
	if (Local.Y * Side > 0.f)
	{
		OutReason = LOCTEXT("WindowOutside", "Locked from the inside.");
		return false;
	}
	OutReason = LOCTEXT("WindowOwner", "This is not your house.");
	if (HasAuthority())
	{
		ULOWorldSubsystem* Store = GetWorldStore(this);
		const FLOPlotData* Data = Store ? Store->FindPlot(Plot->PlotId) : nullptr;
		return Data && LOBase::CanUse(*Data, PS->GetProfile().PlayerKey, GetSocial(this));
	}
	return Plot->OwnerName == PS->GetPlayerName() || (Plot->bShared && PS->IsAllyOf(Plot->OwnerName));
}

void ALOHouseWindow::OnInteractCompleted(ALOCharacter* User)
{
	bOpen = !bOpen;
	OnRep_Open();
	ForceNetUpdate();
	UE_LOG(LogLastOut, Log, TEXT("WINDOW %s side %d %s by %s"), Plot ? *Plot->PlotId.ToString() : TEXT("?"), Side, bOpen ? TEXT("open") : TEXT("shut"), *GetNameSafe(User ? User->GetPlayerState() : nullptr));
}

// ---------------------------------------------------------------- Blind cord

ALOWindowCord::ALOWindowCord()
{
	bAlwaysRelevant = true;
	Sign->SetText(FText::GetEmpty());
	StatusLight->SetVisibility(false);
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> CordLook(TEXT("/Game/LastOut/Materials/MI_LO_HotelCream.MI_LO_HotelCream"));
	Mesh->SetMaterial(0, CordLook.Object);
	Mesh->SetRelativeScale3D(FVector(0.03f, 0.03f, 0.9f));
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void ALOWindowCord::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ALOWindowCord, Window);
}

void ALOWindowCord::Setup(ALOHouseWindow* InWindow)
{
	Window = InWindow;
	// Beside the frame (it is 224 wide), a little into the room, hanging from just under the head.
	const FTransform At = InWindow->GetActorTransform();
	SetActorLocationAndRotation(At.TransformPositionNoScale(FVector(124.f, -InWindow->Side * 18.f, 10.f)), InWindow->GetActorRotation());
	SetReplicateMovement(true);
}

FText ALOWindowCord::GetInteractPrompt(const ALOCharacter* User) const
{
	return Window && Window->bBlinds ? LOCTEXT("BlindsUp", "Blinds: up") : LOCTEXT("BlindsDown", "Blinds: down");
}

bool ALOWindowCord::CanInteract(const ALOCharacter* User, FText& OutReason) const
{
	return Window && Window->CanWork(User, OutReason);
}

void ALOWindowCord::OnInteractCompleted(ALOCharacter* User)
{
	if (!Window)
	{
		return;
	}
	Window->bBlinds = !Window->bBlinds;
	Window->OnRep_Open();
	Window->ForceNetUpdate();
	UE_LOG(LogLastOut, Log, TEXT("BLINDS %s side %d %s by %s"), Window->Plot ? *Window->Plot->PlotId.ToString() : TEXT("?"), Window->Side, Window->bBlinds ? TEXT("down") : TEXT("up"), *GetNameSafe(User ? User->GetPlayerState() : nullptr));
}

int32 LOBase::FuseDefence(const TArray<FName>& Fuses)
{
	int32 Total = 0;
	bool bRed = false;
	for (const FName& Id : Fuses)
	{
		const FLOItemRow* Row = ULOGameSettings::FindItem(Id);
		const int32 Value = Row ? Row->Defence : 0;
		if (Row && Row->Tier >= 4)
		{
			Total += bRed ? 0 : Value;
			bRed = true;
			continue;
		}
		Total += Value;
	}
	return Total;
}

FString LOBase::CanFitFuse(const TArray<FName>& Fuses, FName ItemId, int32 Tier)
{
	const FLOItemRow* Row = ULOGameSettings::FindItem(ItemId);
	if (!Row || Row->Defence <= 0)
	{
		return TEXT("That is not a fuse.");
	}
	if (Fuses.Num() >= FuseSlots(Tier))
	{
		return TEXT("The security box is full. Pull a fuse first.");
	}
	if (Row->Tier >= 4 && Fuses.ContainsByPredicate([](const FName& Id) { const FLOItemRow* Other = ULOGameSettings::FindItem(Id); return Other && Other->Tier >= 4; }))
	{
		return TEXT("Only one red fuse fits a security box.");
	}
	return FString();
}

int32 LOBase::BreachingCarried(const FLOInventoryData& Inventory)
{
	int32 Total = 0;
	for (const FLOItemInstance& Item : Inventory.Items)
	{
		const FLOItemRow* Row = ULOGameSettings::FindItem(Item.ItemId);
		Total += Row ? Row->Breaching * Item.Quantity : 0;
	}
	return Total;
}

bool LOBase::UseBreaching(FLOInventoryData& Inventory, int32 Defence)
{
	if (BreachingCarried(Inventory) < Defence)
	{
		return false;
	}
	TArray<TPair<int32, FName>> Tools;
	for (const FLOItemInstance& Item : Inventory.Items)
	{
		const FLOItemRow* Row = ULOGameSettings::FindItem(Item.ItemId);
		for (int32 Copy = 0; Row && Row->Breaching > 0 && Copy < Item.Quantity; ++Copy)
		{
			Tools.Add({ Row->Breaching, Item.ItemId });
		}
	}
	Tools.Sort([](const TPair<int32, FName>& A, const TPair<int32, FName>& B) { return A.Key > B.Key; });
	// Strongest first, but never a big tool where a smaller one finishes the job.
	int32 Left = Defence;
	while (Left > 0 && Tools.Num() > 0)
	{
		int32 Pick = 0;
		for (int32 Index = Tools.Num() - 1; Index >= 0; --Index)
		{
			if (Tools[Index].Key >= Left) { Pick = Index; break; }
		}
		Left -= Tools[Pick].Key;
		if (!Inventory.Consume(Tools[Pick].Value, 1))
		{
			return false;
		}
		Tools.RemoveAt(Pick);
	}
	return Left <= 0;
}

bool ALOPlotStation::IsBreaching(const ALOCharacter* User) const
{
	const ALOPlayerState* PS = User ? User->GetPlayerState<ALOPlayerState>() : nullptr;
	// Party and clan of the owner are never raiders here, mask or not.
	return PS && Plot && PS->PlayerRole == ELOPlayerRole::Raider && PS->bMaskOn && Plot->OwnerName != PS->GetPlayerName() && !PS->IsAllyOf(Plot->OwnerName);
}

FText ALOPlotStation::GetInteractPrompt(const ALOCharacter* User) const
{
	if (Kind == ELOStationKind::Door)
	{
		return IsBreaching(User) ? FText::Format(LOCTEXT("Breach", "Breach the door (defence {0})"), Plot ? Plot->GetDefence() : 1) : bOpen ? LOCTEXT("DoorClose", "Close door") : LOCTEXT("DoorOpen", "Open door");
	}
	if (Kind == ELOStationKind::Storage)
	{
		return IsBreaching(User) ? LOCTEXT("Steal", "Take from the storage") : LOCTEXT("Storage", "Open storage");
	}
	return Kind == ELOStationKind::Workshop ? LOCTEXT("Workshop", "Use the workshop") : Kind == ELOStationKind::Desk ? LOCTEXT("Desk", "Laundering desk")
		: Kind == ELOStationKind::Wardrobe ? LOCTEXT("Wardrobe", "Change clothes") : Kind == ELOStationKind::Board ? LOCTEXT("Board", "Inspect the Operation Board")
		: Kind == ELOStationKind::Plan ? LOCTEXT("Plan", "House Plan") : LOCTEXT("Garage", "Open the garage");
}

bool ALOPlotStation::CanInteract(const ALOCharacter* User, FText& OutReason) const
{
	const ALOPlayerState* PS = User ? User->GetPlayerState<ALOPlayerState>() : nullptr;
	if (!PS || !Plot)
	{
		return false;
	}
	if (IsBreaching(User))
	{
		if (Plot->Tier <= 1)
		{
			OutReason = LOCTEXT("BreachTier", "Nobody raids the starter plots.");
			return false;
		}
		if (Kind == ELOStationKind::Door)
		{
			const int32 Defence = Plot->GetDefence(), Carried = LOBase::BreachingCarried(PS->Inventory);
			OutReason = Plot->IsBreached() ? LOCTEXT("BreachDone", "Already breached.")
				: FText::Format(LOCTEXT("BreachTool", "Defence {0}, your breaching {1}. Bring decoders, hack tablets or charges."), Defence, Carried);
			return !Plot->IsBreached() && Carried >= Defence;
		}
		OutReason = LOCTEXT("BreachFirst", "Breach the door first.");
		return Kind == ELOStationKind::Storage && Plot->IsBreached();
	}
	if (Kind != ELOStationKind::Door && (PS->bIncidentActive || PS->PlayerRole != ELOPlayerRole::Settler))
	{
		OutReason = LOCTEXT("StationCalm", "Not while you are hot or on duty.");
		return false;
	}
	OutReason = LOCTEXT("StationOwner", "This is not yours to use.");
	if (HasAuthority())
	{
		ULOWorldSubsystem* Store = GetWorldStore(this);
		const FLOPlotData* Data = Store ? Store->FindPlot(Plot->PlotId) : nullptr;
		return Data && LOBase::CanUse(*Data, PS->GetProfile().PlayerKey, GetSocial(this));
	}
	return Plot->OwnerName == PS->GetPlayerName() || (Plot->bShared && PS->IsAllyOf(Plot->OwnerName));
}

float ALOPlotStation::GetInteractSecondsFor(const ALOCharacter* User) const
{
	return !IsBreaching(User) ? 0.f : Kind == ELOStationKind::Door ? 10.f + 6.f * (Plot ? Plot->GetDefence() : 1) : 4.f;
}

void ALOPlotStation::OnInteractStarted(ALOCharacter* User)
{
	if (Kind == ELOStationKind::Door && IsBreaching(User))
	{
		GetWorld()->GetAuthGameMode<ALOGameMode>()->StartBreach(User, this);
	}
}

void ALOPlotStation::OnInteractCancelled(ALOCharacter* User)
{
	if (ALOGameMode* GameMode = GetWorld()->GetAuthGameMode<ALOGameMode>(); GameMode && IsBreaching(User))
	{
		GameMode->ScheduleIncidentEnd(User->GetPlayerState<ALOPlayerState>());
	}
}

void ALOPlotStation::OnInteractCompleted(ALOCharacter* User)
{
	ALOPlayerController* PC = User->GetController<ALOPlayerController>();
	ALOGameMode* GameMode = GetWorld()->GetAuthGameMode<ALOGameMode>();
	if (!PC || !GameMode)
	{
		return;
	}
	if (IsBreaching(User))
	{
		if (Kind == ELOStationKind::Door)
		{
			GameMode->FinishBreach(PC, this);
		}
		else
		{
			GameMode->StealFromPlot(PC, Plot);
		}
		return;
	}
	if (Kind == ELOStationKind::Door)
	{
		SetOpen(!bOpen);
		return;
	}
	GameMode->ViewPlot(PC, Plot);
	if (Kind == ELOStationKind::Desk)
	{
		GameMode->OpenMoney(PC, ELOMoneyPlace::Desk);
		return;
	}
	if (Kind == ELOStationKind::Wardrobe || Kind == ELOStationKind::Board || Kind == ELOStationKind::Plan)
	{
		PC->ClientOpenPage(uint8(Kind == ELOStationKind::Board ? ELOMenuPage::Board : Kind == ELOStationKind::Plan ? ELOMenuPage::HousePlan : ELOMenuPage::Wardrobe));
		return;
	}
	PC->ClientOpenPage(uint8(Kind == ELOStationKind::Storage ? ELOMenuPage::Storage : Kind == ELOStationKind::Workshop ? ELOMenuPage::Workshop : ELOMenuPage::Vehicles));
}

// ---------------------------------------------------------------- Territory

ALOTerritory::ALOTerritory()
{
	bAlwaysRelevant = true;
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cylinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	Mesh->SetStaticMesh(Cylinder.Object);
	SetArtName(TEXT("SM_LO_Flag"));
	Mesh->SetRelativeScale3D(FVector(0.3f, 0.3f, 4.f));
	Sign->SetRelativeLocation(FVector(0, 0, 60.f));
	Sign->SetWorldSize(60.f);
}

void ALOTerritory::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ALOTerritory, TerritoryId);
	DOREPLIFETIME(ALOTerritory, OwnerName);
	DOREPLIFETIME(ALOTerritory, ClanId);
}

void ALOTerritory::BeginPlay()
{
	Super::BeginPlay();
	if (HasAuthority())
	{
		Sync();
	}
	OnRep_Holder();
}

void ALOTerritory::Sync()
{
	ULOWorldSubsystem* Store = GetWorldStore(this);
	const FLOTerritoryData* Data = Store ? Store->FindTerritory(TerritoryId) : nullptr;
	OwnerName = Data ? Data->OwnerName : FString();
	ClanId = Data ? Data->ClanId : FGuid();
	OnRep_Holder();
	ForceNetUpdate();
}

void ALOTerritory::OnRep_Holder()
{
	if (!Sign || !StatusLight)
	{
		return;
	}
	Sign->SetText(FText::FromString(FString::Printf(TEXT("%s\n%s"), *DisplayName.ToString(), OwnerName.IsEmpty() ? TEXT("UNCLAIMED") : *OwnerName)));
	StatusLight->SetLightColor(OwnerName.IsEmpty() ? FLinearColor(0.6f, 0.6f, 0.6f) : FLinearColor(1.f, 0.5f, 0.1f));
}

bool ALOTerritory::IsHeldBy(const ALOPlayerState* PS) const
{
	return PS && !OwnerName.IsEmpty() && (ClanId.IsValid() ? PS->ClanId == ClanId : OwnerName == PS->GetPlayerName());
}

FText ALOTerritory::GetInteractPrompt(const ALOCharacter* User) const
{
	return IsHeldBy(User ? User->GetPlayerState<ALOPlayerState>() : nullptr) ? LOCTEXT("TerrCollect", "Collect income") : FText::Format(LOCTEXT("TerrTake", "Take {0}"), DisplayName);
}

bool ALOTerritory::CanInteract(const ALOCharacter* User, FText& OutReason) const
{
	const ALOPlayerState* PS = User ? User->GetPlayerState<ALOPlayerState>() : nullptr;
	OutReason = LOCTEXT("TerrMask", "Mask up to take this.");
	return PS && (IsHeldBy(PS) ? PS->PlayerRole != ELOPlayerRole::Bluefor : PS->PlayerRole == ELOPlayerRole::Raider && PS->bMaskOn);
}

float ALOTerritory::GetInteractSecondsFor(const ALOCharacter* User) const { return IsHeldBy(User ? User->GetPlayerState<ALOPlayerState>() : nullptr) ? 1.f : 12.f; }

void ALOTerritory::OnInteractStarted(ALOCharacter* User)
{
	const ALOPlayerState* PS = User->GetPlayerState<ALOPlayerState>();
	if (!IsHeldBy(PS) && !OwnerName.IsEmpty())
	{
		for (TActorIterator<ALOPlayerState> It(GetWorld()); It; ++It)
		{
			if (ALOPlayerController* PC = Cast<ALOPlayerController>(It->GetPlayerController()); PC && IsHeldBy(*It))
			{
				PC->ClientNotify(FText::Format(LOCTEXT("TerrLose", "{0} is being taken!"), DisplayName));
			}
		}
	}
}

void ALOTerritory::OnInteractCompleted(ALOCharacter* User)
{
	if (ALOPlayerController* PC = User->GetController<ALOPlayerController>())
	{
		GetWorld()->GetAuthGameMode<ALOGameMode>()->UseTerritory(PC, this);
	}
}

// ---------------------------------------------------------------- Stash

ALOStash::ALOStash()
{
	bAlwaysRelevant = true;
	SetArtName(TEXT("SM_LO_StashBox"));
	Sign->SetText(LOCTEXT("SignStash", "DEAD DROP"));
	StatusLight->SetLightColor(FLinearColor(0.1f, 1.f, 0.3f));
}

FText ALOStash::GetInteractPrompt(const ALOCharacter* User) const { return LOCTEXT("UseStash", "Clean your haul"); }

bool ALOStash::CanInteract(const ALOCharacter* User, FText& OutReason) const
{
	const ALOPlayerState* PS = User ? User->GetPlayerState<ALOPlayerState>() : nullptr;
	OutReason = LOCTEXT("StashNone", "Nothing here for you.");
	return PS && PS->PlayerRole == ELOPlayerRole::Raider;
}

void ALOStash::OnInteractCompleted(ALOCharacter* User)
{
	if (ALOPlayerController* PC = User->GetController<ALOPlayerController>())
	{
		GetWorld()->GetAuthGameMode<ALOGameMode>()->CleanHaul(PC);
	}
}

#undef LOCTEXT_NAMESPACE
