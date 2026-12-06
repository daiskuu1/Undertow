using UnrealBuildTool;

public class Undertow : ModuleRules
{
	public Undertow(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		PublicDependencyModuleNames.AddRange(new string[] { "RHI", "RenderCore", "Core", "CoreUObject", "Engine", "InputCore" });
		PrivateDependencyModuleNames.Add("SlateCore");
	}
}
