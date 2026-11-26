using UnrealBuildTool;

public class CelestFrontendApi : ModuleRules
{
    public CelestFrontendApi(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PublicDependencyModuleNames.AddRange(new[] { "Core", "CoreUObject", "Engine", "DeveloperSettings", "UMG" });
        PrivateDependencyModuleNames.AddRange(new[] { "HTTP", "Json", "SlateCore", "Slate", "InputCore", "EnhancedInput", "MoviePlayer", "LevelSequence", "MovieScene", "MovieSceneTracks", "GeometryCore", "GeometryFramework", "Niagara" });
        if (Target.bBuildEditor) PrivateDependencyModuleNames.AddRange(new[] { "UnrealEd", "UMGEditor", "Kismet", "AnimGraph", "BlueprintGraph", "AssetRegistry" });
    }
}
