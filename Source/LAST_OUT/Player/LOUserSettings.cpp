// LAST OUT - per-player client settings: the look settings the engine does not keep itself.
#include "Player/LOUserSettings.h"
#include "Engine/Engine.h"
#include "HAL/IConsoleManager.h"

namespace
{
	void SetVar(const TCHAR* Name, int32 Value)
	{
		if (IConsoleVariable* Var = IConsoleManager::Get().FindConsoleVariable(Name))
		{
			Var->Set(Value, ECVF_SetByGameSetting);
		}
	}
}

void ULOUserSettings::ApplyLook() const
{
	if (GEngine)
	{
		GEngine->DisplayGamma = FMath::Clamp(Brightness, 1.6f, 3.0f);
	}
	SetVar(TEXT("r.MotionBlurQuality"), bMotionBlur ? 3 : 0);
	SetVar(TEXT("r.FilmGrain"), bFilmGrain ? 1 : 0);
	SetVar(TEXT("r.AntiAliasingMethod"), AntiAliasing == 0 || AntiAliasing == 1 || AntiAliasing == 2 ? AntiAliasing : 4);
}

void ULOUserSettings::ApplyNonResolutionSettings()
{
	Super::ApplyNonResolutionSettings();
	ApplyLook();
}
