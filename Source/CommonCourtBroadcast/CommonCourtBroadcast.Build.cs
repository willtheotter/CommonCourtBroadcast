using UnrealBuildTool;

public class CommonCourtBroadcast : ModuleRules
{
	public CommonCourtBroadcast(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "DeveloperSettings", "ImageCore", "RenderCore", "MediaAssets" });

		// The motion check reads the editor's level viewport (what the operator actually sees).
		if (Target.bBuildEditor)
		{
			PrivateDependencyModuleNames.AddRange(new string[] { "UnrealEd", "Slate", "SlateCore" });
		}
	}
}
