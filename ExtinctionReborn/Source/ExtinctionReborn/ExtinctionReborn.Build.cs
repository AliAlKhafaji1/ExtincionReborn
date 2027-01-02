
using UnrealBuildTool;

public class ExtinctionReborn : ModuleRules
{
    public ExtinctionReborn(ReadOnlyTargetRules Target)
        : base(Target)
    {
        PublicIncludePaths.Add(ModuleDirectory);
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

        PublicDependencyModuleNames.AddRange(
            new string[]
            {
                "Core",
                "CoreUObject",
                "Engine",
                "InputCore",
                "EnhancedInput",
                "UMG",
                "ImageCore",
                "Slate",
                "SlateCore",
                "AIModule",
                "NavigationSystem",
                "GameplayTasks",
                "AnimationCore",
                "Landscape"
            }
        );

        PrivateDependencyModuleNames.AddRange(
            new string[]
            {
            }
        );

        if (Target.bBuildEditor)
        {
            PrivateDependencyModuleNames.AddRange(
                new string[]
                {
                    "UnrealEd"
                }
            );
        }
    }
}
