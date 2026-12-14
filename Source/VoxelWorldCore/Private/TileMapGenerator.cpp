#include "TileMapGenerator.h"

#include "VoxelDataPacket.h"

FBox UTileMapGenerator::ComputeTileBounds(const FTileGenerationRequest& Request)
{
    const double TileMeters = Request.TileResolution * Request.MetersPerVoxel;
    const FVector Min(
        Request.Coordinate.X * TileMeters,
        Request.Coordinate.Y * TileMeters,
        0.0);
    const FVector Max(Min.X + TileMeters, Min.Y + TileMeters, TileMeters);
    return FBox(Min, Max);
}

FGeneratedTile UTileMapGenerator::GenerateTile(const FTileGenerationRequest& Request, const TArray<TScriptInterface<IVoxelDataSource>>& Sources) const
{
    FGeneratedTile Result;
    Result.Coordinate = Request.Coordinate;
    Result.CoordinateReferenceSystem = Request.CoordinateReferenceSystem;
    Result.Bounds = ComputeTileBounds(Request);

    const double LoadStart = FPlatformTime::Seconds();
    FVoxelLoadRequest LoadRequest;
    LoadRequest.WorldBounds = Result.Bounds;
    LoadRequest.TargetResolution = Request.MetersPerVoxel;

    for (const TScriptInterface<IVoxelDataSource>& Source : Sources)
    {
        if (!Source || !Source->CanProvideData(Result.Bounds))
        {
            continue;
        }

        UVoxelDataPacket* Packet = Source->LoadRegionAsync(LoadRequest).Get();
        if (!Packet)
        {
            continue;
        }

        Result.SourceLabels.Add(Source->GetDisplayName().ToString());

        if (Packet->HeightData.Num() > 0)
        {
            Result.HeightValues.Append(Packet->HeightData);
            continue;
        }

        if (Packet->RawData.Num() > 0)
        {
            Result.HeightValues.Reserve(Result.HeightValues.Num() + Packet->RawData.Num());
            for (const uint8 Value : Packet->RawData)
            {
                Result.HeightValues.Add(static_cast<float>(Value));
            }
        }
    }

    Result.DataLoadSeconds = FPlatformTime::Seconds() - LoadStart;

    const double MeshPrepStart = FPlatformTime::Seconds();
    if (Result.HeightValues.Num() == 0)
    {
        const int32 VoxelCount = Request.TileResolution * Request.TileResolution;
        Result.HeightValues.Init(0.0f, VoxelCount);
    }
    Result.MeshPrepSeconds = FPlatformTime::Seconds() - MeshPrepStart;

    return Result;
}
