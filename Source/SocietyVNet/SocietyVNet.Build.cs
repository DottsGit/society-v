using UnrealBuildTool;

public class SocietyVNet : ModuleRules
{
	public SocietyVNet(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreOnline",
			"CoreUObject",
			"Engine",
			"NetCore",
			"Json",
			"JsonUtilities",
			"SocietyVCore"
		});
	}
}
