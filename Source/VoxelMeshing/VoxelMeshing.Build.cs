using UnrealBuildTool;

public class VoxelMeshing : ModuleRules
{
    public VoxelMeshing(ReadOnlyTargetRules Target) : base(Target)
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
    }
}
