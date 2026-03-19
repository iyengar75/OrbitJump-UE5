using UnrealBuildTool;
using System.Collections.Generic;

public class OrbitJumpEditorTarget : TargetRules
{
	public OrbitJumpEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.AddRange(new string[] { "OrbitJump" });
	}
}
