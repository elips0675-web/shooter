using UnrealBuildTool;

public class ProjectDeadZone : ModuleRules
{
    public ProjectDeadZone(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

        // Исходники паков используют #include "Player/..." (от корня модуля),
        // а с BuildSettingsVersion.V2+ корень модуля сам в include-путь не входит.
        PublicIncludePaths.Add(ModuleDirectory);

        PublicDependencyModuleNames.AddRange(new string[]
        {
            "Core", "CoreUObject", "Engine", "InputCore",
            "EnhancedInput", "PhysicsCore", "NetCore", "AIModule"
        });
    }
}
