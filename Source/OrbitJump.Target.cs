using UnrealBuildTool;
using System.Collections.Generic;

public class OrbitJumpTarget : TargetRules
{
	public OrbitJumpTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.AddRange(new string[] { "OrbitJump" });
	}
}
