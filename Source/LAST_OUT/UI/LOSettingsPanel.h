// LAST OUT - the settings pages, shared by the main menu and the in-game menu (O).
// Graphics (every engine quality group, render scale, anti-aliasing, auto-detect), Display (window, resolution,
// frame cap, v-sync, brightness, motion blur, film grain) and Camera (field of view). Every change applies at once
// and is saved to GameUserSettings.ini.
#pragma once

#include "CoreMinimal.h"

class SVerticalBox;

namespace LOSettingsPanel
{
	/** Adds the tab strip and the chosen tab's rows to Root. Refresh rebuilds the owner's page after a change. */
	/** Controls, if set, adds a fourth "Controls" tab whose rows the owner draws (the in-game menu's key options). */
	void Build(TSharedRef<SVerticalBox> Root, int32& Tab, TFunction<void()> Refresh, TFunction<void(TSharedRef<SVerticalBox>)> Controls = nullptr);
}
