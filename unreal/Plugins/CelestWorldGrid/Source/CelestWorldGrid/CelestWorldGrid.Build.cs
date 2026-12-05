using UnrealBuildTool;

public class CelestWorldGrid : ModuleRules
{
    public CelestWorldGrid(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PrivateDependencyModuleNames.AddRange(new[]
        {
            "Core", "CoreUObject", "EditorFramework", "Engine", "InputCore", "Landscape", "UnrealEd", "LevelEditor",
            "Slate", "SlateCore", "ToolMenus", "GeometryCore", "GeometryFramework"
        });
    }
}
