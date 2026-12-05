#include "World/LODoor.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "EngineUtils.h"
#include "GameFramework/Character.h"
#include "UObject/ConstructorHelpers.h"

ALODoor::ALODoor()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickInterval = 0.f;
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent = Root;
	auto Leaf = [&](const TCHAR* Hinge, const TCHAR* Name, TObjectPtr<USceneComponent>& OutHinge, TObjectPtr<UStaticMeshComponent>& OutLeaf)
	{
		OutHinge = CreateDefaultSubobject<USceneComponent>(Hinge);
		OutHinge->SetupAttachment(Root);
		OutLeaf = CreateDefaultSubobject<UStaticMeshComponent>(Name);
		OutLeaf->SetupAttachment(OutHinge);
		OutLeaf->SetStaticMesh(Cube.Object);
		// Blocks bullets and the camera, never people.
		OutLeaf->SetCollisionProfileName(TEXT("BlockAllDynamic"));
		OutLeaf->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
		OutLeaf->SetCanEverAffectNavigation(false);
	};
	Leaf(TEXT("HingeA"), TEXT("LeafA"), HingeA, LeafA);
	Leaf(TEXT("HingeB"), TEXT("LeafB"), HingeB, LeafB);
	HandleA = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("HandleA"));
	HandleA->SetupAttachment(LeafA);
	HandleA->SetStaticMesh(Cube.Object);
	HandleA->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void ALODoor::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	Layout();
}

void ALODoor::Layout()
{
	const float W = Size.X, H = Size.Y;
	const float Leaf = bSlide ? W * 0.5f : W;
	const float Thick = bSlide ? 3.f : 5.f;
	// Hinges at the left edge (A) and, for sliding pairs, the right edge (B). Leaves run along local +Y.
	HingeA->SetRelativeLocation(FVector(0, -W * 0.5f, 0));
	HingeB->SetRelativeLocation(FVector(0, W * 0.5f, 0));
	LeafA->SetRelativeLocation(FVector(0, Leaf * 0.5f, H * 0.5f));
	LeafA->SetRelativeScale3D(FVector(Thick, Leaf - 2.f, H - 2.f) / 100.f);
	LeafB->SetRelativeLocation(FVector(0, -Leaf * 0.5f, H * 0.5f));
	LeafB->SetRelativeScale3D(FVector(Thick, Leaf - 2.f, H - 2.f) / 100.f);
	LeafB->SetVisibility(bSlide);
	LeafB->SetCollisionEnabled(bSlide ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision);
	// The handle lives in the leaf's own 100-unit cube space, at the far edge from the hinge.
	HandleA->SetRelativeLocation(FVector(0, 40.f, -5.f));
	HandleA->SetRelativeScale3D(FVector(14.f / Thick, 3.f / (Leaf - 2.f), 28.f / (H - 2.f)));
	HandleA->SetVisibility(!bSlide);
	if (LeafMaterial)
	{
		LeafA->SetMaterial(0, LeafMaterial);
		LeafB->SetMaterial(0, LeafMaterial);
	}
	if (HandleMaterial)
	{
		HandleA->SetMaterial(0, HandleMaterial);
	}
}

void ALODoor::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Check -= DeltaSeconds;
	if (Check <= 0.f)
	{
		Check = 0.15f + FMath::FRand() * 0.05f;
		bWantOpen = false;
		const FVector Here = GetActorLocation() + FVector(0, 0, Size.Y * 0.5f);
		for (TActorIterator<ACharacter> It(GetWorld()); It; ++It)
		{
			const FVector Offset = It->GetActorLocation() - Here;
			if (Offset.SizeSquared() < FMath::Square(OpenDistance))
			{
				if (!bWantOpen && Open < 0.05f)
				{
					// Swing away from whoever arrives first.
					SwingSign = FVector::DotProduct(Offset, GetActorForwardVector()) > 0.f ? -1.f : 1.f;
				}
				bWantOpen = true;
				break;
			}
		}
	}
	const float Target = bWantOpen ? 1.f : 0.f;
	if (FMath::IsNearlyEqual(Open, Target, 0.001f))
	{
		return;
	}
	Open = FMath::FInterpConstantTo(Open, Target, DeltaSeconds, bWantOpen ? 2.6f : 1.6f);
	const float Eased = Open * Open * (3.f - 2.f * Open);
	if (bSlide)
	{
		const float Leaf = Size.X * 0.5f;
		LeafA->SetRelativeLocation(FVector(0, Leaf * 0.5f - Eased * Leaf * 0.92f, Size.Y * 0.5f));
		LeafB->SetRelativeLocation(FVector(0, -Leaf * 0.5f + Eased * Leaf * 0.92f, Size.Y * 0.5f));
	}
	else
	{
		HingeA->SetRelativeRotation(FRotator(0, SwingSign * 95.f * Eased, 0));
	}
}
