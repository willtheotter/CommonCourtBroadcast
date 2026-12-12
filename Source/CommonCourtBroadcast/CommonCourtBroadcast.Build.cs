using UnrealBuildTool;

public class CommonCourtBroadcast : ModuleRules
{
	public CommonCourtBroadcast(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "DeveloperSettings", "ImageCore", "RenderCore" });
	}
}
