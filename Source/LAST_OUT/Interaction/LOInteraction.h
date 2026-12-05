// LAST OUT - server-controlled interactions. Press/Hold is purely a client input choice.
#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "UObject/Interface.h"
#include "LOInteraction.generated.h"

class ALOCharacter;

UINTERFACE(MinimalAPI)
class ULOInteractable : public UInterface
{
	GENERATED_BODY()
};

class ILOInteractable
{
	GENERATED_BODY()

public:
	/** Shown on clients, so it may only read replicated state. */
	virtual FText GetInteractPrompt(const ALOCharacter* User) const = 0;
	/** Checked by the server at the start, continuously, and again at completion. */
	virtual bool CanInteract(const ALOCharacter* User, FText& OutReason) const = 0;
	virtual float GetInteractSeconds() const { return 0.f; }
	/** Same, when it depends on who is asking. */
	virtual float GetInteractSecondsFor(const ALOCharacter* User) const { return GetInteractSeconds(); }
	virtual float GetInteractRange() const { return 260.f; }
	virtual void OnInteractStarted(ALOCharacter* User) {}
	virtual void OnInteractCancelled(ALOCharacter* User) {}
	virtual void OnInteractCompleted(ALOCharacter* User) = 0;
};

USTRUCT()
struct FLOInteractState
{
	GENERATED_BODY()

	UPROPERTY() TObjectPtr<AActor> Target;
	/** Server world time. */
	UPROPERTY() float StartTime = 0.f;
	UPROPERTY() float Duration = 0.f;
	/** Last request the server has finished with, successfully or not. */
	UPROPERTY() int32 FinishedRequest = 0;
	UPROPERTY() int32 ActiveRequest = 0;
};

UCLASS(ClassGroup = LastOut, meta = (BlueprintSpawnableComponent))
class LAST_OUT_API ULOInteractionComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	ULOInteractionComponent();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& Out) const override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* Func) override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

	/** Client input. */
	void InputPressed(AActor* Candidate);
	void InputReleased();

	/** Owner client: waiting on, or inside, an interaction. */
	bool IsBusy() const;
	const FLOInteractState& GetState() const { return State; }
	float GetProgress() const;

	/** Server: any reason to stop. Grants nothing. */
	void CancelActive(const FText& Reason);

	static bool IsInRange(const ALOCharacter* User, const AActor* Target, float Slack);

private:
	UFUNCTION(Server, Reliable) void ServerBegin(AActor* Target, int32 Request);
	UFUNCTION(Server, Reliable) void ServerCancel(int32 Request);

	bool Check(AActor* Target, float Slack, FText& OutReason) const;
	void Finish();

	UPROPERTY(Replicated) FLOInteractState State;

	int32 LocalRequest = 0;
	/** Input mode captured when the interaction began, so a settings change waits for the next one. */
	bool bLocalHold = false;
};
