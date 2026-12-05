// LAST OUT

using UnrealBuildTool;

public class LAST_OUT : ModuleRules
{
	public LAST_OUT(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		// Systems live in folders under the module root (Core, Inventory, Profile, ...).
		PublicIncludePaths.Add(ModuleDirectory);

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core", "CoreUObject", "Engine", "InputCore", "EnhancedInput", "DeveloperSettings", "NetCore"
		});

		PrivateDependencyModuleNames.AddRange(new string[]
		{
			"Slate", "SlateCore", "RenderCore", "RHI", "Json", "JsonUtilities", "Niagara",
			// The State service and its clients talk JSON over HTTP (see LAST_OUT_SERVER_DESIGN.md).
			"HTTP", "HTTPServer"
		});
	}
}
