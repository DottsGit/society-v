using UnrealBuildTool;
using System.Collections.Generic;

public class SocietyVEditorTarget : TargetRules
{
	public SocietyVEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.V8;
		IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_9;
		ExtraModuleNames.AddRange(new string[] { "SocietyVCore", "SocietyVNet", "SocietyV" });
	}
}
