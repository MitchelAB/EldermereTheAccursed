using UnrealBuildTool;

public class WarlockStoryEditorTarget : TargetRules
{
    public WarlockStoryEditorTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Editor;
        DefaultBuildSettings = BuildSettingsVersion.V8;
        IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_9;
        ExtraModuleNames.Add("WarlockStory");
    }
}
