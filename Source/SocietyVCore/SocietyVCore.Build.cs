using UnrealBuildTool;

public class SocietyVCore : ModuleRules
{
	public SocietyVCore(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Json",
			"JsonUtilities"
		});
	}
}
