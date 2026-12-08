using UnrealBuildTool;

public class IOExtendedEditor : ModuleRules
{
	public IOExtendedEditor(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		PrivateDependencyModuleNames.AddRange(new[] {
			"Core", "CoreUObject", "Engine", "IOExtended", "UnrealEd", "Slate", "SlateCore",
			"Projects", "ApplicationCore", "InputCore", "PlacementMode", "WorkspaceMenuStructure"
		});
	}
}
