using UnrealBuildTool;

public class WarlockStory : ModuleRules
{
    public WarlockStory(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

        PublicDependencyModuleNames.AddRange(new[] { "Core", "CoreUObject", "Engine", "InputCore" });
        PrivateDependencyModuleNames.AddRange(new[] { "AIModule", "ApplicationCore", "EnhancedInput", "GameplayTags", "Json", "NavigationSystem", "Niagara", "RenderCore", "SlateCore", "UMG" });
        if (Target.bBuildEditor)
        {
            PrivateDependencyModuleNames.Add("NiagaraEditor");
        }
    }
}
