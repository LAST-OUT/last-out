// LAST OUT - per-player client settings.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameUserSettings.h"
#include "InputCoreTypes.h"
#include "Core/LOTypes.h"
#include "LOUserSettings.generated.h"

// Get() lives in LOPlayerState.cpp.

UCLASS(Config = GameUserSettings)
class LAST_OUT_API ULOUserSettings : public UGameUserSettings
{
	GENERATED_BODY()

public:
	UPROPERTY(Config, BlueprintReadWrite, Category = "Last Out") ELOInteractMode InteractMode = ELOInteractMode::Press;
	UPROPERTY(Config, BlueprintReadWrite, Category = "Last Out") FKey InteractKey = EKeys::E;

	// Chosen in the main menu and sent to the server on joining.
	UPROPERTY(Config, BlueprintReadWrite, Category = "Last Out") FString PlayerName = TEXT("Newcomer");
	UPROPERTY(Config, BlueprintReadWrite, Category = "Last Out") int32 Body = 0;
	UPROPERTY(Config, BlueprintReadWrite, Category = "Last Out") int32 Skin = 1;
	UPROPERTY(Config, BlueprintReadWrite, Category = "Last Out") int32 Mark = 0;
	/** FLOStyle::Pack(): face, hair, eyes, beard and clothing colours. */
	UPROPERTY(Config, BlueprintReadWrite, Category = "Last Out") int32 Style = 0;
	UPROPERTY(Config, BlueprintReadWrite, Category = "Last Out") bool bCharacterMade = false;
	/** The tattoo picked at the end of the intake cutscene; sent as ?Tattoo= and worn as a patch (PatchRaven etc). */
	UPROPERTY(Config, BlueprintReadWrite, Category = "Last Out") FName IntakeTattoo;
	UPROPERTY(Config, BlueprintReadWrite, Category = "Last Out") FName LastServer;

	// Look settings the engine does not keep itself (see ApplyLook).
	UPROPERTY(Config, BlueprintReadWrite, Category = "Last Out") float FieldOfView = 90.f;
	/** Display gamma: 2.2 is neutral, higher is brighter. */
	UPROPERTY(Config, BlueprintReadWrite, Category = "Last Out") float Brightness = 2.2f;
	UPROPERTY(Config, BlueprintReadWrite, Category = "Last Out") bool bMotionBlur = false;
	UPROPERTY(Config, BlueprintReadWrite, Category = "Last Out") bool bFilmGrain = true;
	/** 0 off, 1 FXAA, 2 TAA, 4 TSR (r.AntiAliasingMethod). */
	UPROPERTY(Config, BlueprintReadWrite, Category = "Last Out") int32 AntiAliasing = 4;

	static ULOUserSettings& Get();

	/** Pushes brightness, motion blur, film grain and anti-aliasing to the engine; the camera reads FieldOfView itself. */
	void ApplyLook() const;

	virtual void ApplyNonResolutionSettings() override;
};
