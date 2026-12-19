using UnrealBuildTool;

public class VoxelDataIngest : ModuleRules
{
    public VoxelDataIngest(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

        PublicDependencyModuleNames.AddRange(
            new string[]
            {
                "Core",
                "CoreUObject",
                "Engine",
                "VoxelWorldCore"
            }
        );

        PrivateDependencyModuleNames.AddRange(
            new string[]
            {
                "Projects"
            }
        );

        PrivateIncludePaths.Add(System.IO.Path.Combine(ModuleDirectory, "..", "open_universe"));
    }
}
