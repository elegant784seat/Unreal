using UnrealBuildTool;

public class HollowWatchTarget : TargetRules
{
    public HollowWatchTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Game;
        DefaultBuildSettings = BuildSettingsVersion.Latest;
        IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
        ExtraModuleNames.Add("HollowWatch");
    }
}
