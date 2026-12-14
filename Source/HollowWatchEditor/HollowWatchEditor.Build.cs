using UnrealBuildTool;

public class HollowWatchEditor : ModuleRules
{
    public HollowWatchEditor(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PrivateDependencyModuleNames.AddRange(new[] {
            "Core", "CoreUObject", "Engine", "HollowWatch", "UnrealEd", "AssetRegistry",
            "AnimGraph", "AnimGraphRuntime", "BlueprintGraph", "Kismet", "NavigationSystem"
        });
    }
}
