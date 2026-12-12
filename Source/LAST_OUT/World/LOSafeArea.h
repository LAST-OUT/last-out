// LAST OUT - the safe area on the main map (FOB Bravo and Bravo Town): the gates in and out, and the supply
// terminals that hand out the starter kit, keep the Cash Stash and show the unlock board.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "World/LOWorldActors.h"
#include "LOSafeArea.generated.h"

class UBoxComponent;
class ALOCharacter;

/**
 * A gate in the safe area's wall. Walk or drive into its box: the screen fades, and you (or your vehicle with everyone
 * in it) come out at the marker on the other side, on the same map. The markers are TargetPoints tagged
 * "SafeGate_<GateName>_In" and "SafeGate_<GateName>_Out"; place them outside the box, facing away from the gate.
 */
UCLASS()
class LAST_OUT_API ALOSafeGate : public AActor
{
	GENERATED_BODY()

public:
	ALOSafeGate();
	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Last Out") FName GateName = TEXT("North");
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Last Out") FVector BoxExtent = FVector(300.0, 900.0, 400.0);
	/** Seconds the screen takes to go black before the move. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Last Out") float FadeSeconds = 0.4f;
	UPROPERTY(VisibleAnywhere, Category = "Last Out") TObjectPtr<UBoxComponent> Box;

	/** Where something standing at From comes out: the marker on the far side. False when the markers are missing. */
	bool FindExit(const FVector& From, FTransform& OutExit) const;
	/** Server: fades everyone involved and moves them after FadeSeconds. Pawns on foot or a whole vehicle. */
	void Pass(AActor* Mover);
	/** A walker or a driver's vehicle entering (or still in) the box goes through. */
	void Consider(AActor* Other);

private:
	UFUNCTION() void OnEnter(UPrimitiveComponent* Overlapped, AActor* Other, UPrimitiveComponent* OtherComp, int32 BodyIndex, bool bSweep, const FHitResult& Sweep);
	/** Movers on their way through, so arriving back next to a box does not bounce them. */
	TMap<TWeakObjectPtr<AActor>, double> Busy;
};

UENUM(BlueprintType)
enum class ELODeskService : uint8
{
	/** Starter kit, with directions to the locker and the travel board. */
	Kit,
	/** Cash Stash: money kept safe from arrests. */
	Stash,
	/** The unlock board. */
	Board,
};

/** A supply terminal in the safe area. Settlers only, like the old station counter. */
UCLASS()
class LAST_OUT_API ALOSafeDesk : public ALOInteractableActor
{
	GENERATED_BODY()

public:
	ALOSafeDesk();
	virtual void OnConstruction(const FTransform& Transform) override;
	virtual FText GetInteractPrompt(const ALOCharacter* User) const override;
	virtual bool CanInteract(const ALOCharacter* User, FText& OutReason) const override;
	virtual void OnInteractCompleted(ALOCharacter* User) override;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Last Out") ELODeskService Service = ELODeskService::Kit;
};
