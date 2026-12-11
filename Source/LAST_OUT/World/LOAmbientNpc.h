// LAST OUT - background residents and workers. No AI and no alerts, and players walk through them, but they can be
// shot: a killed NPC drops the "Npc<Kind>" loot for its killer, lies there a while, then comes back on its route.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "LOAmbientNpc.generated.h"

class ALOPlayerState;
class UCapsuleComponent;
class ULOBodyComponent;

UENUM()
enum class ELONpcState : uint8 { Alive, Dead, Gone };

/**
 * Walks a closed route. The position is worked out from server time on each client, so everyone sees the same
 * people in the same places without any network traffic.
 */
UCLASS()
class LAST_OUT_API ALOAmbientNpc : public AActor
{
	GENERATED_BODY()

public:
	ALOAmbientNpc();
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& Out) const override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Last Out") TObjectPtr<ULOBodyComponent> Person;

	/** Settler, Worker or Guard. Picks the clothes; the rest of the look comes from where they were placed. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Last Out") FName Kind = TEXT("Settler");
	/** Points relative to where the actor is placed. The actor's own spot is the first point. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Last Out", meta = (MakeEditWidget)) TArray<FVector> Route;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Last Out") float Speed = 110.f;
	/** Seconds spent standing at every point. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Last Out") float PauseSeconds = 2.f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Last Out") float TimeOffset = 0.f;

	/** Shots find this; it blocks nothing, so people still walk through. */
	UPROPERTY(VisibleAnywhere, Category = "Last Out") TObjectPtr<UCapsuleComponent> Hitbox;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Last Out") float MaxHealth = 60.f;
	/** How long the body lies there to be looted, and how long until the person walks the route again. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Last Out") float BodySeconds = 60.f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Last Out") float RespawnSeconds = 300.f;

	UPROPERTY(ReplicatedUsing = OnRep_State, BlueprintReadOnly, Category = "Last Out") ELONpcState State = ELONpcState::Alive;
	/** Where the body lies. Sent because each machine walks the route on its own clock. */
	UPROPERTY(Replicated) FVector_NetQuantize DeadAt;
	UPROPERTY(Replicated) float DeadYaw = 0.f;

	bool IsAlive() const { return State == ELONpcState::Alive; }
	/** Safe ground protects NPCs the way it protects players, and Settlers never fight. */
	bool CanBeHurtBy(const ALOPlayerState* By) const;
	/** Server. True when the hit counted. */
	bool Hurt(ALOPlayerState* By, float Amount, bool bHead);
	/** The loot row a body of this kind drops. */
	FName GetLootId() const;

private:
	UFUNCTION() void OnRep_State();
	void Die(ALOPlayerState* By);
	void RemoveBody();
	void Revive();
	float Health = 60.f;
	FTimerHandle StateTimer;
	TArray<FVector> Points;
	double LoopSeconds = 0.0;
};