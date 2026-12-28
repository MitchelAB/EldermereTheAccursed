using UnrealBuildTool;

public class EldermereTheAccursedTarget : TargetRules
{
    public EldermereTheAccursedTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Game;
        DefaultBuildSettings = BuildSettingsVersion.V8;
        IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_9;
        ExtraModuleNames.Add("EldermereTheAccursed");
    }
}
