using UnrealBuildTool;
using System.Collections.Generic;

public class SocietyVServerTarget : TargetRules
{
	public SocietyVServerTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Server;
		DefaultBuildSettings = BuildSettingsVersion.V8;
		IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_9;
		ExtraModuleNames.AddRange(new string[] { "SocietyVCore", "SocietyVNet", "SocietyV" });
	}
}
