#include "World/LOAmbientNpc.h"

#include "Components/CapsuleComponent.h"
#include "Components/SceneComponent.h"
#include "Game/LOGameMode.h"
#include "Net/UnrealNetwork.h"
#include "Player/LOPlayerState.h"
#include "TimerManager.h"
#include "World/LOWorldActors.h"
#include "Core/LOTypes.h"
#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"
#include "Player/LOBody.h"

ALOAmbientNpc::ALOAmbientNpc()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent->SetMobility(EComponentMobility::Movable);
	Person = CreateDefaultSubobject<ULOBodyComponent>(TEXT("Person"));
	Person->SetupAttachment(RootComponent);
	// The root stands on the floor.
	Hitbox = CreateDefaultSubobject<UCapsuleComponent>(TEXT("Hitbox"));
	Hitbox->SetupAttachment(RootComponent);
	Hitbox->InitCapsuleSize(34.f, 88.f);
	Hitbox->SetRelativeLocation(FVector(0, 0, 90.f));
	Hitbox->SetCollisionObjectType(ECC_Pawn);
	Hitbox->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Hitbox->SetCollisionResponseToAllChannels(ECR_Ignore);
	Hitbox->SetGenerateOverlapEvents(false);
	Hitbox->SetCanEverAffectNavigation(false);
	bReplicates = true;
	SetReplicatingMovement(false);
	// Every client keeps every person (they are part of the map) and nothing is sent until one dies or comes back.
	bAlwaysRelevant = true;
	NetDormancy = DORM_Initial;
}

void ALOAmbientNpc::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ALOAmbientNpc, State);
	DOREPLIFETIME(ALOAmbientNpc, DeadAt);
	DOREPLIFETIME(ALOAmbientNpc, DeadYaw);
}

FName ALOAmbientNpc::GetLootId() const
{
	const FName Row(*(TEXT("Npc") + Kind.ToString()));
	return ULOGameSettings::FindObjective(Row) ? Row : FName(TEXT("NpcSettler"));
}

bool ALOAmbientNpc::CanBeHurtBy(const ALOPlayerState* By) const
{
	if (!IsAlive() || !By || By->PlayerRole == ELOPlayerRole::Settler || By->CellSeconds > 0)
	{
		return false;
	}
	return ULOGameSettings::FindZone(ALOZoneVolume::GetZoneAt(GetWorld(), GetActorLocation())).bAllowPvP;
}

bool ALOAmbientNpc::Hurt(ALOPlayerState* By, float Amount, bool bHead)
{
	if (!HasAuthority() || Amount <= 0.f || !CanBeHurtBy(By))
	{
		return false;
	}
	Health = FMath::Max(0.f, Health - Amount * (bHead ? ULOGameSettings::Get().HeadshotScale : 1.f));
	if (Health <= 0.f)
	{
		Die(By);
	}
	return true;
}

void ALOAmbientNpc::Die(ALOPlayerState* By)
{
	State = ELONpcState::Dead;
	DeadAt = GetActorLocation();
	DeadYaw = GetActorRotation().Yaw;
	OnRep_State();
	FlushNetDormancy();
	if (ALOGameMode* GameMode = GetWorld()->GetAuthGameMode<ALOGameMode>())
	{
		// Killing a bystander is a crime like killing a player who is not a Raider; a security guard like a guard.
		GameMode->AddHeat(By, Kind == TEXT("Guard") ? 1.f : 1.5f);
		// A body always has something in its pockets: the pool rolls each item on its own, so roll again when empty.
		FLOInventoryData Bag;
		for (int32 Try = 0; Try < 5 && Bag.Items.IsEmpty(); ++Try)
		{
			GameMode->GrantRaidLoot(By, GetLootId(), DeadAt, Bag);
		}
		GameMode->DropItems(Bag.Items, DeadAt, ALOZoneVolume::GetZoneAt(GetWorld(), DeadAt));
	}
	UE_LOG(LogLastOut, Log, TEXT("NPC down %s (%s) by %s"), *GetName(), *Kind.ToString(), By ? *By->GetPlayerName() : TEXT("?"));
	GetWorldTimerManager().SetTimer(StateTimer, this, &ALOAmbientNpc::RemoveBody, FMath::Max(1.f, BodySeconds), false);
}

void ALOAmbientNpc::RemoveBody()
{
	State = ELONpcState::Gone;
	OnRep_State();
	FlushNetDormancy();
	GetWorldTimerManager().SetTimer(StateTimer, this, &ALOAmbientNpc::Revive, FMath::Max(1.f, RespawnSeconds - BodySeconds), false);
}

void ALOAmbientNpc::Revive()
{
	Health = MaxHealth;
	State = ELONpcState::Alive;
	OnRep_State();
	FlushNetDormancy();
}

void ALOAmbientNpc::OnRep_State()
{
	Hitbox->SetCollisionEnabled(IsAlive() ? ECollisionEnabled::QueryOnly : ECollisionEnabled::NoCollision);
	Person->SetHiddenInGame(State == ELONpcState::Gone, true);
	if (State == ELONpcState::Dead)
	{
		SetActorLocationAndRotation(FVector(DeadAt), FRotator(0.0, DeadYaw, 0.0));
		FLOPose Pose;
		Pose.bDead = true;
		Person->SetPose(Pose);
	}
	else if (IsAlive())
	{
		Person->SetPose(FLOPose());
	}
}

void ALOAmbientNpc::BeginPlay()
{
	Super::BeginPlay();
	Points.Add(GetActorLocation());
	for (const FVector& Point : Route)
	{
		Points.Add(GetActorTransform().TransformPosition(Point));
	}
	for (int32 Index = 0; Index < Points.Num(); ++Index)
	{
		LoopSeconds += FVector::Dist(Points[Index], Points[(Index + 1) % Points.Num()]) / FMath::Max(1.f, Speed) + FMath::Max(0.f, PauseSeconds);
	}
	const uint32 Seed = GetTypeHash(FIntVector(GetActorLocation()));
	FLOOutfit Outfit;
	Outfit.bFemale = (Seed & 1) != 0;
	Outfit.Look = (Seed >> 4) % 997;
	Outfit.Skin = ULOGameSettings::GetSkinColor((Seed >> 3) % ULOGameSettings::SkinCount);
	Outfit.Trousers = FMath::Lerp(FLinearColor(0.02f, 0.025f, 0.035f), FLinearColor(0.1f, 0.08f, 0.05f), ((Seed >> 8) % 7) / 6.f);
	if (Kind == TEXT("Worker"))
	{
		Outfit.Shirt = FLinearColor(0.05f, 0.06f, 0.07f);
		Outfit.Trim = FLinearColor(0.75f, 0.28f, 0.02f);
		Outfit.Headwear = TEXT("SM_LO_HardHat");
		Outfit.Torso = TEXT("SM_LO_Vest");
	}
	else if (Kind == TEXT("Guard"))
	{
		Outfit.Shirt = FLinearColor(0.03f, 0.04f, 0.07f);
		Outfit.Trousers = FLinearColor(0.02f, 0.02f, 0.03f);
		Outfit.Trim = FLinearColor(0.05f, 0.1f, 0.25f);
		Outfit.Headwear = FName(TEXT("SM_LO_Cap"));
		Outfit.Torso = TEXT("SM_LO_Vest");
	}
	else
	{
		const FLinearColor Shirts[] = { FLinearColor(0.2f, 0.06f, 0.04f), FLinearColor(0.05f, 0.11f, 0.12f), FLinearColor(0.25f, 0.2f, 0.12f), FLinearColor(0.07f, 0.1f, 0.05f), FLinearColor(0.16f, 0.15f, 0.15f) };
		Outfit.Shirt = Shirts[(Seed >> 12) % 5];
		Outfit.Headwear = (Seed >> 5) % 3 == 0 ? FName(TEXT("SM_LO_Cap")) : (Seed >> 5) % 3 == 1 ? FName(TEXT("SM_LO_Beanie")) : FName();
		Outfit.Pack = (Seed >> 7) % 3 == 0 ? FName(TEXT("SM_LO_Pack")) : FName();
	}
	Person->Dress(Outfit);
	Health = MaxHealth;
	// The server walks the route too, so shots land where the clients see the person.
	SetActorTickEnabled(Points.Num() > 1 && LoopSeconds > 0.0);
}

void ALOAmbientNpc::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!IsAlive())
	{
		return;
	}
	const AGameStateBase* GameState = GetWorld()->GetGameState();
	double Time = FMath::Fmod((GameState ? GameState->GetServerWorldTimeSeconds() : GetWorld()->GetTimeSeconds()) + TimeOffset, LoopSeconds);
	for (int32 Index = 0; Index < Points.Num(); ++Index)
	{
		if (Time < PauseSeconds)
		{
			SetActorLocation(Points[Index]);
			Person->SetPose(FLOPose());
			return;
		}
		Time -= FMath::Max(0.f, PauseSeconds);
		const FVector Delta = Points[(Index + 1) % Points.Num()] - Points[Index];
		const double Travel = Delta.Size() / FMath::Max(1.f, Speed);
		if (Time < Travel)
		{
			FLOPose Pose;
			Pose.Velocity = FVector(Speed, 0, 0);
			Person->SetPose(Pose);
			const FRotator Facing(0.0, Delta.Rotation().Yaw, 0.0);
			SetActorLocationAndRotation(Points[Index] + Delta * (Time / Travel), FMath::RInterpTo(GetActorRotation(), Facing, DeltaSeconds, 6.f));
			return;
		}
		Time -= Travel;
	}
}
