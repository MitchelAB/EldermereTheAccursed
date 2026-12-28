using UnrealBuildTool;

public class EldermereTheAccursed : ModuleRules
{
    public EldermereTheAccursed(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PrivateDependencyModuleNames.AddRange(new[] { "ProceduralMeshComponent","Sockets","Networking","ApplicationCore" });
        PublicSystemLibraries.AddRange(new[] { "bcrypt.lib","ole32.lib","oleaut32.lib","uuid.lib","iphlpapi.lib","ws2_32.lib" });
        PublicDependencyModuleNames.AddRange(new[] { "Core", "CoreUObject", "Engine", "InputCore", "NavigationSystem", "AIModule", "EnhancedInput", "Niagara", "MovieScene", "LevelSequence", "Json", "JsonUtilities", "RHI", "RenderCore", "UMG", "Slate", "SlateCore", "MoviePlayer" });
    }
}
