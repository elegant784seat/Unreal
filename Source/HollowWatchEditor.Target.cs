using UnrealBuildTool;

public class HollowWatchEditorTarget : TargetRules
{
    public HollowWatchEditorTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Editor;
        DefaultBuildSettings = BuildSettingsVersion.Latest;
        IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
        ExtraModuleNames.AddRange(new[] { "HollowWatch", "HollowWatchEditor" });
    }
}
