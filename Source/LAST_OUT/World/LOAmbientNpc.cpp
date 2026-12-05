#include "World/LOAmbientNpc.h"

#include "Components/SceneComponent.h"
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
	SetActorTickEnabled(Points.Num() > 1 && LoopSeconds > 0.0 && GetNetMode() != NM_DedicatedServer);
}

void ALOAmbientNpc::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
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
