using UnrealBuildTool;

public class IOExtended : ModuleRules
{
	public IOExtended(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		PublicDependencyModuleNames.AddRange(new[] { "Core", "CoreUObject", "Engine" });
		if (Target.bBuildEditor)
			PrivateDependencyModuleNames.Add("Projects");
	}
}
