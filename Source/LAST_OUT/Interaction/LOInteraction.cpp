#include "Interaction/LOInteraction.h"

#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"
#include "Net/UnrealNetwork.h"
#include "Player/LOCharacter.h"
#include "Player/LOPlayerController.h"
#include "Player/LOUserSettings.h"
#include "Core/LOTypes.h"

#define LOCTEXT_NAMESPACE "LastOut"

ULOInteractionComponent::ULOInteractionComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	SetIsReplicatedByDefault(true);
}

void ULOInteractionComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME_CONDITION(ULOInteractionComponent, State, COND_OwnerOnly);
}

bool ULOInteractionComponent::IsBusy() const
{
	return LocalRequest > State.FinishedRequest;
}

float ULOInteractionComponent::GetProgress() const
{
	const AGameStateBase* GameState = GetWorld()->GetGameState();
	if (!State.Target || State.Duration <= 0.f || !GameState)
	{
		return 0.f;
	}
	return FMath::Clamp((GameState->GetServerWorldTimeSeconds() - State.StartTime) / State.Duration, 0.f, 1.f);
}

void ULOInteractionComponent::InputPressed(AActor* Candidate)
{
	if (IsBusy())
	{
		if (!bLocalHold)
		{
			ServerCancel(LocalRequest);
		}
		return;
	}
	if (Candidate)
	{
		bLocalHold = ULOUserSettings::Get().InteractMode == ELOInteractMode::Hold;
		ServerBegin(Candidate, ++LocalRequest);
	}
}

void ULOInteractionComponent::InputReleased()
{
	if (bLocalHold && IsBusy())
	{
		ServerCancel(LocalRequest);
	}
}

bool ULOInteractionComponent::IsInRange(const ALOCharacter* User, const AActor* Target, float Slack)
{
	const ILOInteractable* Interactable = Cast<ILOInteractable>(Target);
	if (!User || !Interactable)
	{
		return false;
	}
	const FBox Box = Target->GetComponentsBoundingBox(true);
	const double DistSq = Box.IsValid ? Box.ComputeSquaredDistanceToPoint(User->GetActorLocation())
		: FVector::DistSquared(User->GetActorLocation(), Target->GetActorLocation());
	return DistSq <= FMath::Square(Interactable->GetInteractRange() + Slack);
}

bool ULOInteractionComponent::Check(AActor* Target, float Slack, FText& OutReason) const
{
	const ALOCharacter* User = Cast<ALOCharacter>(GetOwner());
	const ILOInteractable* Interactable = Cast<ILOInteractable>(Target);
	if (!IsValid(Target) || !Interactable || !User || User->IsDead())
	{
		OutReason = LOCTEXT("Unavailable", "Unavailable.");
		return false;
	}
	if (!IsInRange(User, Target, Slack))
	{
		OutReason = LOCTEXT("TooFar", "Too far away.");
		return false;
	}
	return Interactable->CanInteract(User, OutReason);
}

void ULOInteractionComponent::ServerBegin_Implementation(AActor* Target, int32 Request)
{
	if (Request <= State.FinishedRequest || State.Target)
	{
		return;
	}
	State.ActiveRequest = Request;
	FText Reason;
	if (!Check(Target, 60.f, Reason))
	{
		Finish();
		UE_LOG(LogLastOut, Log, TEXT("INTERACT refused %s: %s"), *GetNameSafe(Target), *Reason.ToString());
		if (ALOPlayerController* PC = Cast<ALOPlayerController>(CastChecked<APawn>(GetOwner())->GetController()))
		{
			PC->ClientNotify(Reason);
		}
		return;
	}
	ILOInteractable* Interactable = Cast<ILOInteractable>(Target);
	ALOCharacter* User = CastChecked<ALOCharacter>(GetOwner());
	State.Duration = Interactable->GetInteractSecondsFor(User);
	if (State.Duration <= 0.f)
	{
		Finish();
		Interactable->OnInteractCompleted(User);
		return;
	}
	State.Target = Target;
	State.StartTime = GetWorld()->GetTimeSeconds();
	Interactable->OnInteractStarted(User);
}

void ULOInteractionComponent::ServerCancel_Implementation(int32 Request)
{
	if (State.Target && Request == State.ActiveRequest)
	{
		CancelActive(LOCTEXT("Cancelled", "Cancelled."));
	}
}

void ULOInteractionComponent::Finish()
{
	State.Target = nullptr;
	State.FinishedRequest = State.ActiveRequest;
}

void ULOInteractionComponent::CancelActive(const FText& Reason)
{
	if (!GetOwner()->HasAuthority() || !State.Target)
	{
		return;
	}
	AActor* Target = State.Target;
	Finish();
	ALOCharacter* User = CastChecked<ALOCharacter>(GetOwner());
	if (ILOInteractable* Interactable = IsValid(Target) ? Cast<ILOInteractable>(Target) : nullptr)
	{
		Interactable->OnInteractCancelled(User);
	}
	if (ALOPlayerController* PC = Cast<ALOPlayerController>(User->GetController()))
	{
		PC->ClientNotify(Reason);
	}
}

void ULOInteractionComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* Func)
{
	Super::TickComponent(DeltaTime, TickType, Func);
	if (!GetOwner()->HasAuthority() || State.ActiveRequest == State.FinishedRequest)
	{
		return;
	}
	FText Reason;
	AActor* Target = State.Target;
	if (!Check(Target, 60.f, Reason))
	{
		if (Target)
		{
			CancelActive(Reason);
		}
		else
		{
			Finish(); // Target was destroyed mid-interaction.
		}
		return;
	}
	if (GetWorld()->GetTimeSeconds() - State.StartTime >= State.Duration)
	{
		// Clear first: completion may kill, extract or destroy things.
		Finish();
		Cast<ILOInteractable>(Target)->OnInteractCompleted(CastChecked<ALOCharacter>(GetOwner()));
	}
}

void ULOInteractionComponent::EndPlay(const EEndPlayReason::Type Reason)
{
	CancelActive(FText::GetEmpty());
	Super::EndPlay(Reason);
}

#undef LOCTEXT_NAMESPACE
