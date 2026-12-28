using UnrealBuildTool;

public class EldermereTheAccursed : ModuleRules
{
    public EldermereTheAccursed(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PublicDependencyModuleNames.AddRange(new[] { "Core", "CoreUObject", "Engine", "InputCore", "NavigationSystem", "AIModule", "EnhancedInput", "Niagara", "MovieScene", "LevelSequence", "Json", "JsonUtilities", "RHI", "RenderCore", "UMG", "Slate", "SlateCore", "MoviePlayer" });
    }
}
