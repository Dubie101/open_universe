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
                "InputCore",
                "ProceduralMeshComponent",
                "VoxelWorldCore",
                "VoxelDataIngest",
                "VoxelMeshing"
            }
        );

        PrivateIncludePaths.Add(System.IO.Path.Combine(ModuleDirectory, "Asset"));
    }
}
