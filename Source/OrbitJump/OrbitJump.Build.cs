using UnrealBuildTool;

public class OrbitJump : ModuleRules
{
	public OrbitJump(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[] {
			"Core",
			"CoreUObject",
			"Engine",
			"InputCore",
			"EnhancedInput",
			"UMG",
			"Slate",
			"SlateCore",
			"Niagara",
			"ProceduralMeshComponent",
			"PhysicsCore"
		});

		PrivateDependencyModuleNames.AddRange(new string[] {
			"MediaAssets"
		});
	}
}
