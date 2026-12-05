// LAST OUT dedicated server (State + instances without a window, renderer or sound).
// Needs Unreal Engine built from source: the Epic Launcher install has no server binaries to link against.
// Build: Engine\Build\BatchFiles\Build.bat LAST_OUTServer Win64 Development -Project="<path>\LAST_OUT.uproject"
// Until then servers run as UnrealEditor-Cmd.exe <map> -server (see Tools/PlayLocal.ps1).

using UnrealBuildTool;
using System.Collections.Generic;

public class LAST_OUTServerTarget : TargetRules
{
	public LAST_OUTServerTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Server;
		DefaultBuildSettings = BuildSettingsVersion.V7;
		IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_8;
		ExtraModuleNames.Add("LAST_OUT");
	}
}
