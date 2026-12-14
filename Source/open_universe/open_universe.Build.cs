using UnrealBuildTool;

public class open_universe : ModuleRules
{
    public open_universe(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

        PublicDependencyModuleNames.AddRange(
            new string[]
            {
                "Core",
                "CoreUObject",
                "Engine",
                "VoxelWorldCore",
                "VoxelDataIngest",
                "VoxelMeshing"
            }
        );
    }
}
