#include "World/LOShopCounter.h"

#include "Components/PointLightComponent.h"
#include "Components/TextRenderComponent.h"
#include "EngineUtils.h"
#include "Game/LOShops.h"
#include "Net/UnrealNetwork.h"
#include "Player/LOCharacter.h"
#include "Player/LOPlayerController.h"
#include "Player/LOPlayerState.h"

#define LOCTEXT_NAMESPACE "LastOut"

ALOShopCounter::ALOShopCounter()
{
	bReplicates = true;
	SetArtName(TEXT("SM_LO_ShopCounter"));
	if (Sign)
	{
		Sign->SetText(LOCTEXT("SignShop", "SHOP"));
	}
	if (StatusLight)
	{
		StatusLight->SetLightColor(FLinearColor(1.f, 0.82f, 0.4f));
	}
}

void ALOShopCounter::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ALOShopCounter, ShopId);
	DOREPLIFETIME(ALOShopCounter, StockLeft);
}

void ALOShopCounter::BeginPlay()
{
	Super::BeginPlay();
	// Map-placed counters can come back without the sign component (seen on dedicated servers): skip the label then.
	const FLOShopRow* Store = LOShops::FindStore(ShopId);
	if (Store && IsValid(Sign))
	{
		Sign->SetText(Store->DisplayName.ToUpper());
	}
	if (HasAuthority())
	{
		Restock();
	}
}

FText ALOShopCounter::GetInteractPrompt(const ALOCharacter* User) const { return LOCTEXT("UseShop", "Shop"); }

FText ALOShopCounter::GetInteractTitle() const
{
	const FLOShopRow* Store = LOShops::FindStore(ShopId);
	return Store ? Store->DisplayName : Super::GetInteractTitle();
}

bool ALOShopCounter::CanInteract(const ALOCharacter* User, FText& OutReason) const
{
	const ALOPlayerState* PS = User ? User->GetPlayerState<ALOPlayerState>() : nullptr;
	if (!PS || PS->PlayerRole == ELOPlayerRole::Bluefor)
	{
		OutReason = LOCTEXT("ShopDuty", "Not on duty. Use your issued gear.");
		return false;
	}
	if (PS->bMaskOn)
	{
		OutReason = LOCTEXT("ShopMask", "Take the mask off first.");
		return false;
	}
	return LOShops::FindStore(ShopId) != nullptr;
}

void ALOShopCounter::OnInteractCompleted(ALOCharacter* User)
{
	if (ALOPlayerController* PC = User ? User->GetController<ALOPlayerController>() : nullptr)
	{
		PC->ClientOpenPage(uint8(ELOMenuPage::Shop));
	}
}

int32 ALOShopCounter::GetLeft(FName ItemId) const
{
	const FLOShopStockLeft* Line = StockLeft.FindByPredicate([ItemId](const FLOShopStockLeft& L) { return L.ItemId == ItemId; });
	return Line ? Line->Left : -1;
}

bool ALOShopCounter::TakeOne(FName ItemId)
{
	if (GetWorld()->GetTimeSeconds() >= NextRestock)
	{
		Restock();
	}
	FLOShopStockLeft* Line = StockLeft.FindByPredicate([ItemId](const FLOShopStockLeft& L) { return L.ItemId == ItemId; });
	if (!Line)
	{
		return true; // No limit.
	}
	if (Line->Left <= 0)
	{
		return false;
	}
	--Line->Left;
	return true;
}

void ALOShopCounter::Restock()
{
	NextRestock = GetWorld()->GetTimeSeconds() + FMath::Max(30.f, RestockSeconds);
	StockLeft.Reset();
	for (const FLOShopRow* Line : LOShops::GetStock(ShopId))
	{
		if (Line->Stock > 0)
		{
			StockLeft.Add({ Line->ItemId, Line->Stock });
		}
	}
}

ALOShopCounter* ALOShopCounter::FindNear(const UWorld* World, const FVector& Location, FName Shop, double Reach)
{
	ALOShopCounter* Best = nullptr;
	double BestDistance = FMath::Square(Reach);
	for (TActorIterator<ALOShopCounter> It(World); It; ++It)
	{
		const double Distance = FVector::DistSquared(It->GetActorLocation(), Location);
		if ((Shop.IsNone() || It->ShopId == Shop) && Distance < BestDistance)
		{
			BestDistance = Distance;
			Best = *It;
		}
	}
	return Best;
}

#undef LOCTEXT_NAMESPACE
