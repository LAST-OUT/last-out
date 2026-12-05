#include "World/LOInfra.h"

#include "Components/PointLightComponent.h"
#include "Components/TextRenderComponent.h"
#include "EngineUtils.h"
#include "Net/UnrealNetwork.h"
#include "Player/LOCharacter.h"
#include "Player/LOPlayerController.h"
#include "World/LOBase.h"

#define LOCTEXT_NAMESPACE "LastOut"

// ---------------------------------------------------------------- Rules

bool LOInfra::IsArms(FName ItemId)
{
	const FLOItemRow* Row = ULOGameSettings::FindItem(ItemId);
	return ItemId.ToString().StartsWith(TEXT("Ammo")) || (Row && (Row->Damage > 0.f || Row->Slot == ELOGearSlot::Primary || Row->Slot == ELOGearSlot::Sidearm));
}

float LOInfra::GearRate(uint8 Mask, FName ItemId)
{
	return Has(Mask, IsArms(ItemId) ? ELOInfraKind::Armoury : ELOInfraKind::Quartermaster) ? ShopRate : 1.f;
}

TArray<ELOInfraKind> LOInfra::Deal(int32 NumSites, int32 Seed)
{
	TArray<int32> Order;
	for (int32 I = 0; I < NumSites; ++I)
	{
		Order.Add(I);
	}
	FRandomStream Rng(Seed);
	for (int32 I = Order.Num() - 1; I > 0; --I)
	{
		Order.Swap(I, Rng.RandRange(0, I));
	}
	TArray<ELOInfraKind> Result;
	Result.Init(ELOInfraKind::None, NumSites);
	for (int32 K = 0; K < FMath::Min(KindCount, NumSites); ++K)
	{
		Result[Order[K]] = ELOInfraKind(K + 1);
	}
	return Result;
}

FText LOInfra::Name(ELOInfraKind Kind)
{
	switch (Kind)
	{
	case ELOInfraKind::Armoury: return LOCTEXT("InfArmoury", "Armoury");
	case ELOInfraKind::Quartermaster: return LOCTEXT("InfQuarter", "Quartermaster");
	case ELOInfraKind::FieldLab: return LOCTEXT("InfLab", "Field Lab");
	default: return FText::GetEmpty();
	}
}

FText LOInfra::Describe(ELOInfraKind Kind)
{
	switch (Kind)
	{
	case ELOInfraKind::Armoury: return LOCTEXT("InfArmouryD", "Weapons and ammunition 15% cheaper at houses nearby.");
	case ELOInfraKind::Quartermaster: return LOCTEXT("InfQuarterD", "Armour, helmets and kit 15% cheaper at houses nearby.");
	case ELOInfraKind::FieldLab: return LOCTEXT("InfLabD", "Workshops nearby finish their jobs 35% faster.");
	default: return FText::GetEmpty();
	}
}

uint8 LOInfra::Near(const UWorld* World, const FVector& Location)
{
	uint8 Mask = 0;
	for (TActorIterator<ALOInfraSite> It(World); It; ++It)
	{
		if (It->Kind != ELOInfraKind::None && FVector::Dist2D(It->GetActorLocation(), Location) <= Radius)
		{
			Mask |= Bit(It->Kind);
		}
	}
	return Mask;
}

// ---------------------------------------------------------------- Site

ALOInfraSite::ALOInfraSite()
{
	bAlwaysRelevant = true;
	Sign->SetText(FText::GetEmpty());
	// The root box is the container (2.6 m deep, 6.1 m long, 2.7 m tall); children are placed in its scaled space.
	Mesh->SetRelativeScale3D(FVector(2.6f, 6.1f, 2.7f));
	// The name sits on the dark band across the container front (front face 106 out, band 102 up from the middle).
	Sign->SetRelativeLocation(FVector(108.f / 2.6f, 0, 86.f / 2.7f));
	Sign->SetWorldSize(34.f);
	StatusLight->SetRelativeLocation(FVector(200.f / 2.6f, 0, 260.f / 2.7f));
	StatusLight->SetIntensity(40.f);
	StatusLight->SetLightColor(FLinearColor(1.f, 0.75f, 0.35f));
	SetArtName(TEXT("SM_LO_InfraDepot"));
}

void ALOInfraSite::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ALOInfraSite, Kind);
}

void ALOInfraSite::OnRep_Kind()
{
	// Signs and lights are client-only: servers do not have them.
	const FLinearColor Color = Kind == ELOInfraKind::Armoury ? FLinearColor(1.f, 0.35f, 0.25f)
		: Kind == ELOInfraKind::Quartermaster ? FLinearColor(0.45f, 0.8f, 1.f) : FLinearColor(0.5f, 1.f, 0.45f);
	if (Sign)
	{
		Sign->SetText(FText::FromString(LOInfra::Name(Kind).ToString().ToUpper()));
		Sign->SetTextRenderColor(Color.ToFColor(true));
	}
	if (StatusLight)
	{
		StatusLight->SetLightColor(Color);
	}
}

FText ALOInfraSite::GetInteractPrompt(const ALOCharacter* User) const
{
	return LOInfra::Name(Kind);
}

bool ALOInfraSite::CanInteract(const ALOCharacter* User, FText& OutReason) const
{
	return User && !User->Vehicle && Kind != ELOInfraKind::None;
}

void ALOInfraSite::OnInteractCompleted(ALOCharacter* User)
{
	if (ALOPlayerController* PC = User ? Cast<ALOPlayerController>(User->GetController()) : nullptr)
	{
		PC->ClientNotify(FText::Format(LOCTEXT("InfCard", "{0}: {1}"), LOInfra::Name(Kind), LOInfra::Describe(Kind)));
	}
}

void ALOInfraSite::DealAll(UWorld* World, int32 Seed)
{
	TArray<ALOInfraSite*> Sites;
	for (TActorIterator<ALOInfraSite> It(World); It; ++It)
	{
		Sites.Add(*It);
	}
	if (Sites.IsEmpty())
	{
		return;
	}
	Sites.Sort([](const ALOInfraSite& A, const ALOInfraSite& B) { return A.SiteIndex < B.SiteIndex; });
	const TArray<ELOInfraKind> Kinds = LOInfra::Deal(Sites.Num(), Seed);
	FString Line;
	for (int32 I = 0; I < Sites.Num(); ++I)
	{
		if (Kinds[I] == ELOInfraKind::None)
		{
			Sites[I]->Destroy();
			continue;
		}
		Sites[I]->Kind = Kinds[I];
		Sites[I]->OnRep_Kind();
		Line += FString::Printf(TEXT(" %s at site %d (%.0f,%.0f);"), *LOInfra::Name(Kinds[I]).ToString(), Sites[I]->SiteIndex, Sites[I]->GetActorLocation().X, Sites[I]->GetActorLocation().Y);
	}
	FString Plots;
	for (TActorIterator<ALOPlot> It(World); It; ++It)
	{
		It->InfraMask = LOInfra::Near(World, It->GetActorLocation());
		if (It->InfraMask)
		{
			Plots += FString::Printf(TEXT(" %s=%d"), *It->PlotId.ToString(), It->InfraMask);
		}
	}
	UE_LOG(LogLastOut, Log, TEXT("INFRA seed %d:%s plots%s"), Seed, *Line, *Plots);
}

#undef LOCTEXT_NAMESPACE
