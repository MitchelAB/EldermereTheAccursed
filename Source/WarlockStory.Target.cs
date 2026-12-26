using UnrealBuildTool;

public class WarlockStoryTarget : TargetRules
{
    public WarlockStoryTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Game;
        DefaultBuildSettings = BuildSettingsVersion.V8;
        IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_9;
        ExtraModuleNames.Add("WarlockStory");
    }
}
