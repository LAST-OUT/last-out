#include "World/LOCashPile.h"

#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Components/PointLightComponent.h"
#include "Core/LOTypes.h"
#include "EngineUtils.h"
#include "World/LOBase.h"
#include "World/LOSecurity.h"
#include "Game/LOGameMode.h"
#include "GameFramework/GameStateBase.h"
#include "Net/UnrealNetwork.h"
#include "Player/LOCharacter.h"
#include "Player/LOPlayerController.h"
#include "Player/LOPlayerState.h"

#define LOCTEXT_NAMESPACE "LastOut"

ALOCashPile::ALOCashPile()
{
	bAlwaysRelevant = true;
	Sign->SetText(FText::GetEmpty());
	StatusLight->SetVisibility(false);
	Mesh->SetCollisionProfileName(TEXT("OverlapAllDynamic"));
	Mesh->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	Mesh->SetRelativeScale3D(FVector(0.6f, 0.5f, 0.25f));
	SetArtName(TEXT("SM_LO_CashPile"));
}

void ALOCashPile::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ALOCashPile, Amount);
	DOREPLIFETIME(ALOCashPile, SellerName);
}

const TCHAR* ALOCashPile::ArtFor(int64 Amount)
{
	return Amount <= 1000 ? TEXT("SM_LO_Cash1") : Amount <= 10000 ? TEXT("SM_LO_Cash2") : Amount <= 20000 ? TEXT("SM_LO_Cash3") : TEXT("SM_LO_Cash4");
}

void ALOCashPile::BeginPlay()
{
	// Amount arrives with the spawn (deferred on the server, in the first bunch on clients).
	SetArtName(ArtFor(Amount));
	if (!IsRunningDedicatedServer() && !ArtMesh.LoadSynchronous())
	{
		SetArtName(TEXT("SM_LO_CashPile"));  // the new models not imported yet
	}
	else
	{
		// The new models stand on their base; the collision box is centred 12.5 above the ground.
		Art->SetWorldLocation(GetActorLocation() - FVector(0, 0, 12.5));
	}
	ApplyArt();
	Super::BeginPlay();
}

ALOCashPile* ALOCashPile::Drop(ALOCharacter* Seller, int64 Amount)
{
	UWorld* World = Seller->GetWorld();
	const ALOPlayerState* PS = Seller->GetPlayerState<ALOPlayerState>();
	const FRotator Facing(0, Seller->GetActorRotation().Yaw, 0);
	FVector At = Seller->GetActorLocation() + Facing.Vector() * 70.0;
	FHitResult Ground;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(LOCashPile), false, Seller);
	if (World->LineTraceSingleByChannel(Ground, At + FVector(0, 0, 40), At - FVector(0, 0, 300), ECC_Visibility, Params))
	{
		At = Ground.ImpactPoint;
	}
	else
	{
		At = Seller->GetActorLocation() - FVector(0, 0, Seller->GetSimpleCollisionHalfHeight());
	}
	const FTransform Where(Facing, At + FVector(0, 0, 12.5));
	ALOCashPile* Pile = World->SpawnActorDeferred<ALOCashPile>(ALOCashPile::StaticClass(), Where, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (!Pile)
	{
		return nullptr;
	}
	Pile->Amount = Amount;
	Pile->SellerName = PS ? PS->GetPlayerName() : FString();
	Pile->FinishSpawning(Where);
	UE_LOG(LogLastOut, Log, TEXT("CASH %lld dropped for %s at %s"), Amount, *Pile->SellerName, *At.ToString());
	return Pile;
}

bool ALOCashPile::IsSeller(const ALOCharacter* User) const
{
	const ALOPlayerState* PS = User ? User->GetPlayerState<ALOPlayerState>() : nullptr;
	return PS && PS->GetPlayerName() == SellerName;
}

FText ALOCashPile::GetInteractPrompt(const ALOCharacter* User) const
{
	const ALOPlayerState* PS = User ? User->GetPlayerState<ALOPlayerState>() : nullptr;
	const FText Money = FText::Format(LOCTEXT("CashSum", "${0}"), FText::AsNumber(Amount));
	if (IsSeller(User))
	{
		return FText::Format(LOCTEXT("TakeCash", "Take your cash ({0})"), Money);
	}
	if (PS && PS->PlayerRole == ELOPlayerRole::Bluefor)
	{
		return FText::Format(LOCTEXT("SeizeCash", "Seize the cash as evidence ({0})"), Money);
	}
	return FText::Format(LOCTEXT("GrabCash", "Grab the cash ({0})"), Money);
}

bool ALOCashPile::CanInteract(const ALOCharacter* User, FText& OutReason) const
{
	const ALOPlayerState* PS = User ? User->GetPlayerState<ALOPlayerState>() : nullptr;
	if (!PS || User->Vehicle || User->IsDead())
	{
		return false;
	}
	if (IsSeller(User) || PS->PlayerRole == ELOPlayerRole::Bluefor || PS->PlayerRole == ELOPlayerRole::Raider)
	{
		return true;
	}
	OutReason = LOCTEXT("CashNotYours", "Not your cash. Only the masked take what is not theirs.");
	return false;
}

float ALOCashPile::GetInteractSecondsFor(const ALOCharacter* User) const
{
	return IsSeller(User) ? 1.5f : 3.f;
}

void ALOCashPile::OnInteractCompleted(ALOCharacter* User)
{
	ALOPlayerState* PS = User ? User->GetPlayerState<ALOPlayerState>() : nullptr;
	if (!PS || IsActorBeingDestroyed())
	{
		return;
	}
	ALOPlayerController* PC = Cast<ALOPlayerController>(User->GetController());
	ALOPlayerController* Seller = nullptr;
	if (const AGameStateBase* GS = GetWorld()->GetGameState())
	{
		for (APlayerState* Other : GS->PlayerArray)
		{
			if (Other && Other->GetPlayerName() == SellerName)
			{
				Seller = Cast<ALOPlayerController>(Other->GetOwner());
			}
		}
	}
	const bool bMine = IsSeller(User);
	const FText Money = FText::Format(LOCTEXT("CashSum", "${0}"), FText::AsNumber(Amount));
	if (!bMine && PS->PlayerRole == ELOPlayerRole::Bluefor)
	{
		// Evidence: the money is gone.
		if (PC) { PC->ClientNotify(FText::Format(LOCTEXT("CashSeized", "{0} seized as evidence."), Money)); }
		if (Seller) { Seller->ClientNotify(LOCTEXT("CashSeizedYours", "BLUEFOR seized the cash from your sale.")); }
		UE_LOG(LogLastOut, Log, TEXT("CASH %lld of %s seized by %s"), Amount, *SellerName, *PS->GetPlayerName());
		Destroy();
		return;
	}
	const int64 Taken = Amount;
	FString Error;
	if (!PS->Commit([Taken](FLOProfile& P, FLOInventoryData&) { P.Currency += Taken; return true; }, Error))
	{
		if (PC) { PC->ClientNotify(FText::FromString(Error)); }
		return;
	}
	if (PC) { PC->ClientNotify(FText::Format(bMine ? LOCTEXT("CashTaken", "Took {0} in cash.") : LOCTEXT("CashGrabbed", "Grabbed {0} that was not yours."), Money)); }
	if (!bMine)
	{
		if (Seller) { Seller->ClientNotify(LOCTEXT("CashStolen", "Someone grabbed the cash from your sale.")); }
		if (ALOGameMode* GameMode = GetWorld()->GetAuthGameMode<ALOGameMode>())
		{
			GameMode->AddHeat(PS, 1.f);
			GameMode->ScheduleIncidentEnd(PS);
		}
	}
	UE_LOG(LogLastOut, Log, TEXT("CASH %lld of %s taken by %s"), Amount, *SellerName, *PS->GetPlayerName());
	Destroy();
}

// ---------------------------------------------------------------- Sell spots

ALOSellSpot::ALOSellSpot()
{
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetHidden(true);
	bReplicates = false;
}

void ALOSellSpot::Shuffle(UWorld* World, int32 Count, int32 Seed)
{
	TArray<ALOSellSpot*> Spots;
	for (TActorIterator<ALOSellSpot> It(World); It; ++It)
	{
		Spots.Add(*It);
	}
	if (Spots.IsEmpty() || Count <= 0)
	{
		return;
	}
	// The same order every run before shuffling, so a seed always gives the same spots.
	Spots.Sort([](const ALOSellSpot& A, const ALOSellSpot& B) { return A.GetName() < B.GetName(); });
	FRandomStream Rng(Seed);
	for (int32 I = Spots.Num() - 1; I > 0; --I)
	{
		Spots.Swap(I, Rng.RandRange(0, I));
	}
	TArray<AActor*> Placed;
	for (TActorIterator<ALOFence> It(World); It; ++It)
	{
		Placed.Add(*It);
	}
	for (AActor* Old : Placed)
	{
		Old->Destroy();
	}
	FString Where;
	for (int32 I = 0; I < FMath::Min(Count, Spots.Num()); ++I)
	{
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		if (ALOFence* Fence = World->SpawnActor<ALOFence>(Spots[I]->GetActorLocation(), Spots[I]->GetActorRotation(), Params))
		{
			Fence->bAlwaysRelevant = true;
			Where += FString::Printf(TEXT("(%.0f,%.0f) "), Spots[I]->GetActorLocation().X, Spots[I]->GetActorLocation().Y);
		}
	}
	UE_LOG(LogLastOut, Log, TEXT("SELLSPOTS seed %d: fence at %s(of %d spots)"), Seed, *Where, Spots.Num());
}

// ---------------------------------------------------------------- Smuggler's van

ALOSmugglerVan::ALOSmugglerVan()
{
	Sign->SetText(LOCTEXT("SignVan", "CARGO  NO PAPERS"));
	Sign->SetRelativeLocation(FVector(-280, 0, 300));
	StatusLight->SetLightColor(FLinearColor(1.f, 0.7f, 0.3f));
	Mesh->SetRelativeScale3D(FVector(5.2f, 2.2f, 2.5f));
	Mesh->SetRelativeLocation(FVector(0, 0, 75));
	SetArtName(TEXT("SM_LO_SmugglerVan"));
}

bool ALOSmugglerVan::IsResident(const UWorld* World, const ALOPlayerState* PS)
{
	if (!PS)
	{
		return false;
	}
	for (TActorIterator<ALOPlot> It(World); It; ++It)
	{
		if (It->OwnerName == PS->GetPlayerName())
		{
			return true;
		}
	}
	return false;
}

float ALOSmugglerVan::Bonus(const UWorld* World, const ALOPlayerState* PS)
{
	int32 Held = 0;
	for (TActorIterator<ALOTerritory> It(World); It; ++It)
	{
		Held += It->IsHeldBy(PS) ? 1 : 0;
	}
	return 0.1f * FMath::Min(Held, 3);
}

FText ALOSmugglerVan::GetInteractPrompt(const ALOCharacter* User) const
{
	return LOCTEXT("UseVan", "Smuggler's van");
}

bool ALOSmugglerVan::CanInteract(const ALOCharacter* User, FText& OutReason) const
{
	const ALOPlayerState* PS = User ? User->GetPlayerState<ALOPlayerState>() : nullptr;
	if (!PS || User->Vehicle)
	{
		return false;
	}
	if (PS->PlayerRole == ELOPlayerRole::Bluefor)
	{
		OutReason = LOCTEXT("VanCop", "The van is empty when you look.");
		return false;
	}
	if (!IsResident(GetWorld(), PS))
	{
		OutReason = LOCTEXT("VanResident", "Residents only. Get a plot out here first.");
		return false;
	}
	return true;
}

void ALOSmugglerVan::OnInteractCompleted(ALOCharacter* User)
{
	if (ALOPlayerController* PC = User ? Cast<ALOPlayerController>(User->GetController()) : nullptr)
	{
		PC->ClientOpenPage(uint8(ELOMenuPage::Smuggler));
	}
}

#undef LOCTEXT_NAMESPACE
