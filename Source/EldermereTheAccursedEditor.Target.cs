using UnrealBuildTool;

public class EldermereTheAccursedEditorTarget : TargetRules
{
    public EldermereTheAccursedEditorTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Editor;
        DefaultBuildSettings = BuildSettingsVersion.V8;
        IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_9;
        ExtraModuleNames.Add("EldermereTheAccursed");
    }
}
