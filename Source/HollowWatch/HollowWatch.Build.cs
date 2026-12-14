using UnrealBuildTool;

public class HollowWatch : ModuleRules
{
    public HollowWatch(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PublicDependencyModuleNames.AddRange(new[] {
            "Core", "CoreUObject", "Engine", "InputCore", "AIModule", "NavigationSystem"
        });
    }
}
