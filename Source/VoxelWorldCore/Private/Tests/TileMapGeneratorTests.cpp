#if WITH_DEV_AUTOMATION_TESTS

#include "RealityScanMeshExporter.h"
#include "TileMapGenerator.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FTileResolutionLimitsTest,
    "OpenUniverse.Tiles.ResolutionLimits",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FTileResolutionLimitsTest::RunTest(const FString& Parameters)
{
    UTileMapGenerator* Generator = NewObject<UTileMapGenerator>();
    URealityScanMeshExporter* Exporter = NewObject<URealityScanMeshExporter>();
    TArray<TScriptInterface<IVoxelDataSource>> Sources;
    FTileGenerationRequest Request;

    for (const int32 Resolution : {0, -1, 2049, MAX_int32})
    {
        Request.TileResolution = Resolution;
        const FGeneratedTile Tile = Generator->GenerateTile(Request, Sources);
        TestEqual(TEXT("Invalid resolution produces no samples"), Tile.HeightValues.Num(), 0);
        TestFalse(TEXT("Invalid resolution produces invalid bounds"), Tile.Bounds.IsValid != 0);
        FString MeshPath;
        FString MetadataPath;
        TestFalse(TEXT("Invalid tile cannot be exported"), Exporter->ExportTileAsObj(Tile, TEXT("."), MeshPath, MetadataPath));
    }

    for (const int32 Resolution : {1, 128, 2048})
    {
        Request.TileResolution = Resolution;
        const FGeneratedTile Tile = Generator->GenerateTile(Request, Sources);
        TestEqual(TEXT("Valid resolution produces a square grid"), Tile.HeightValues.Num(), Resolution * Resolution);
        TestTrue(TEXT("Valid resolution produces valid bounds"), Tile.Bounds.IsValid != 0);
        TestEqual(TEXT("Bounds reflect the requested resolution"), Tile.Bounds.Max.X, static_cast<double>(Resolution));
    }

    return true;
}

#endif
