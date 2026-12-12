// LAST OUT - title, character and server pages, and the playable opening. All local: nothing here touches a server profile.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "GameFramework/PlayerController.h"
#include "LOFrontEnd.generated.h"

class SLOFrontEnd;
class UCameraComponent;
class UPointLightComponent;
class UStaticMeshComponent;
class UTextRenderComponent;

/** The character being made, standing in the menu scene. */
UCLASS()
class LAST_OUT_API ALOMenuPerson : public AActor
{
	GENERATED_BODY()

public:
	ALOMenuPerson();
	virtual void Tick(float DeltaSeconds) override;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Last Out") TObjectPtr<class ULOBodyComponent> Person;
	/** Degrees the character page has turned the preview. */
	float Turn = 0.f;
	/** ELOGesture shown on the preview. */
	uint8 Sign = 0;
	/** The title page's person sits on the cell bunk; the character page's stands in the studio. */
	bool bSeated = false;
	/** The intake outfit (white top, orange shorts) instead of the chosen clothes. */
	bool bIntake = false;

private:
	float Turned = 0.f;
};

UCLASS()
class LAST_OUT_API ALOFrontEndController : public APlayerController
{
	GENERATED_BODY()

public:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;
	virtual void PlayerTick(float DeltaTime) override;

	void StartOpening();
	/** Index into ULOGameSettings::Servers. */
	void JoinServer(int32 Index);
	/** The bright grey studio (character page) or the dark cell (every other page). */
	void ShowScene(bool bStudio);
	/** The standing person in the studio, which the character page turns. */
	ALOMenuPerson* GetStudioPerson() const { return StudioPerson.Get(); }

private:
	/** Builds the two menu sets out of the map's way: a holding cell and a photo studio, each with its camera. */
	void BuildSets();
	UPROPERTY() TObjectPtr<AActor> CellCamera;
	UPROPERTY() TObjectPtr<AActor> StudioCamera;
	TWeakObjectPtr<ALOMenuPerson> StudioPerson;

	/** Asks the server's State for a Black Perch copy (party first), retrying while one starts. */
	void JoinViaState(int32 Index, int32 Attempt);
	void TravelToServer(const FString& Address);
	bool bJoining = false;

	TSharedPtr<SLOFrontEnd> Page;
	double AutoNext = 0.0;
	int32 AutoStep = 0;
};

UCLASS()
class LAST_OUT_API ALOFrontEndMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	ALOFrontEndMode();
};

// ---------------------------------------------------------------- Opening

/** What the player does in the holding yard, in order. */
UENUM(BlueprintType)
enum class ELOOpeningStep : uint8
{
	IntakeTag,
	InkMark,
	PryBar,
	BreakWall,
	CableCar,
	Done
};

/** One thing to use. Only the current step reacts. */
UCLASS()
class LAST_OUT_API ALOOpeningPoint : public AActor
{
	GENERATED_BODY()

public:
	ALOOpeningPoint();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Last Out") TObjectPtr<UStaticMeshComponent> Mesh;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Last Out") TObjectPtr<UTextRenderComponent> Sign;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Last Out") TObjectPtr<UPointLightComponent> Light;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Last Out") ELOOpeningStep Step = ELOOpeningStep::IntakeTag;
	/** The breakable wall: how many hits it takes. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Last Out") int32 Hits = 1;

	void SetActive(bool bActive);
};

UCLASS()
class LAST_OUT_API ALOOpeningPawn : public ACharacter
{
	GENERATED_BODY()

public:
	ALOOpeningPawn();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Last Out") TObjectPtr<UCameraComponent> Camera;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Last Out") TObjectPtr<UStaticMeshComponent> Bar;
};

UCLASS()
class LAST_OUT_API ALOOpeningController : public APlayerController
{
	GENERATED_BODY()

public:
	virtual void BeginPlay() override;
	virtual void PlayerTick(float DeltaTime) override;

	FText GetObjective() const;
	FText GetPrompt() const;
	ELOOpeningStep GetStep() const { return Step; }
	bool IsChoosingTattoo() const { return bChoosingTattoo; }
	/** The tattoo cards at the end of the intake: four patches, picked with 1-4 or a click. */
	static int32 NumTattoos();
	static FName GetTattooId(int32 Index);
	static FText GetTattooName(int32 Index);
	static FText GetTattooLine(int32 Index);
	/** Card rectangle (X, Y, W, H) on a W x H screen. */
	static FVector4f GetTattooCard(int32 Index, float ScreenW, float ScreenH);
	int32 GetHoveredTattoo() const;

private:
	ALOOpeningPoint* FindPoint(ELOOpeningStep For) const;
	bool IsNear(const ALOOpeningPoint* Point) const;
	void Use();
	void Advance();
	void Leave();

	ELOOpeningStep Step = ELOOpeningStep::IntakeTag;
	/** The intake is a cutscene now: it walks itself through every step, then asks for a tattoo. */
	void PlayBeat();
	void StartTattooChoice();
	void PickTattoo(int32 Index);
	bool bChoosingTattoo = false;
	int32 HitsDone = 0;
	float Swing = 0.f;
	double AutoNext = 0.0;
};

UCLASS()
class LAST_OUT_API ALOOpeningHUD : public AHUD
{
	GENERATED_BODY()

public:
	virtual void DrawHUD() override;
};

UCLASS()
class LAST_OUT_API ALOOpeningMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	ALOOpeningMode();
};
