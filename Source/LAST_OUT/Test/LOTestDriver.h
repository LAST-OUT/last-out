// LAST OUT - scripted test client. Presses real keys through the input stack on a networked client.
// Enabled with -LOTestClient -LOScenario=Raider|Bluefor|Disconnect. See Tools/RunMultiplayerTest.ps1.
#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "LOTestDriver.generated.h"

class ALOCharacter;
class ALOPlayerController;
class ALOPlayerState;

UCLASS()
class ULOTestDriver : public UActorComponent
{
	GENERATED_BODY()

public:
	ULOTestDriver();
	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* Func) override;

private:
	struct FStep
	{
		FString Name;
		TFunction<void()> Enter;
		TFunction<bool()> Until;
		double Timeout = 15.0;
		/** When > 0, wait this long and then require Until once, proving something did NOT happen. */
		double SettleSeconds = 0.0;
	};

	void Step(const FString& Name, TFunction<void()> Enter, TFunction<bool()> Until, double Timeout = 15.0);
	void After(const FString& Name, double Seconds, TFunction<void()> Enter, TFunction<bool()> Check);
	void GoTo(const FString& Name, TFunction<AActor*()> Find, TFunction<bool()> Extra = nullptr);

	void BuildRaider();
	void BuildBluefor();
	void BuildShift(bool bMate);
	void BuildArrest(bool bSuspect);
	/** E at the terminal, then Rookie on the duty page. */
	void StartDuty(const FString& Name);
	void BuildDisconnect();
	void BuildCrash(bool bRejoin);
	void BuildOutskirts(bool bBurglar);
	void BuildSneak();
	void BuildSentry();
	void BuildIsleLoot();
	void BuildSwim();
	void BuildNpcKill();
	void BuildGear();
	void BuildRoad(bool bDriver);
	void BuildSafe();
	void BuildRoutes();
	void BuildDowntown();
	void BuildHeist();
	void BuildVaultGuard(bool bGuard);
	void BuildRoadOut(bool bOfficer);
	void BuildTour();
	/** Walks with normal movement input, so it fails if the geometry is blocked. Z is the floor height. */
	void WalkTo(const FString& Name, const FVector& Floor);

	ALOPlayerController* PC() const;
	ALOPlayerState* PS() const;
	ALOCharacter* Me() const;
	AActor* FindNamed(UClass* Class, FName Tag) const;
	/** The safe area terminal for a service (uint8 ELODeskService). */
	AActor* FindDesk(uint8 Service) const;
	/** Standing on safe ground: no fighting, no masks. */
	bool InSafeArea() const;
	ALOCharacter* FindRaider() const;
	int32 CountContainers(double Within = 0.0) const;
	void Key(const FKey& InKey, bool bDown) const;
	void Tap(const FKey& InKey);
	void Face(const AActor* Target) const;
	void Connect(const FString& Url);
	void Finish(bool bOk);

	TArray<FStep> Steps;
	TArray<TPair<double, FKey>> Releases;
};
