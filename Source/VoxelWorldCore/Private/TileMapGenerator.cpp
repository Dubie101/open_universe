#include "TileMapGenerator.h"

#include "VoxelDataPacket.h"

namespace
{
template <typename TValue>
void AccumulateResampledGrid(
    const TArray<TValue>& SourceValues,
    const FBox& SourceBounds,
    const FBox& TargetBounds,
    int32 TargetResolution,
    TArray<float>& OutSums,
    TArray<int32>& OutSampleCounts)
{
    const int32 SourceResolution = FMath::RoundToInt(FMath::Sqrt(static_cast<double>(SourceValues.Num())));
    if (SourceResolution <= 0 || static_cast<int64>(SourceResolution) * SourceResolution != SourceValues.Num())
    {
        return;
    }

    const FBox EffectiveSourceBounds = SourceBounds.IsValid ? SourceBounds : TargetBounds;
    const FVector SourceSize = EffectiveSourceBounds.GetSize();
    const FVector TargetSize = TargetBounds.GetSize();
    if (SourceSize.X <= SMALL_NUMBER || SourceSize.Y <= SMALL_NUMBER
        || TargetSize.X <= SMALL_NUMBER || TargetSize.Y <= SMALL_NUMBER)
    {
        return;
    }

    for (int32 Y = 0; Y < TargetResolution; ++Y)
    {
        const double TargetV = TargetResolution > 1
            ? static_cast<double>(Y) / (TargetResolution - 1)
            : 0.5;
        const double WorldY = TargetBounds.Min.Y + TargetSize.Y * TargetV;
        const double SourceV = (WorldY - EffectiveSourceBounds.Min.Y) / SourceSize.Y;
        if (SourceV < 0.0 || SourceV > 1.0)
        {
            continue;
        }

        const double SourceY = SourceV * (SourceResolution - 1);
        const int32 Y0 = FMath::FloorToInt(SourceY);
        const int32 Y1 = FMath::Min(Y0 + 1, SourceResolution - 1);
        const double YAlpha = SourceY - Y0;

        for (int32 X = 0; X < TargetResolution; ++X)
        {
            const double TargetU = TargetResolution > 1
                ? static_cast<double>(X) / (TargetResolution - 1)
                : 0.5;
            const double WorldX = TargetBounds.Min.X + TargetSize.X * TargetU;
            const double SourceU = (WorldX - EffectiveSourceBounds.Min.X) / SourceSize.X;
            if (SourceU < 0.0 || SourceU > 1.0)
            {
                continue;
            }

            const double SourceX = SourceU * (SourceResolution - 1);
            const int32 X0 = FMath::FloorToInt(SourceX);
            const int32 X1 = FMath::Min(X0 + 1, SourceResolution - 1);
            const double XAlpha = SourceX - X0;

            const double Top = FMath::Lerp(
                static_cast<double>(SourceValues[Y0 * SourceResolution + X0]),
                static_cast<double>(SourceValues[Y0 * SourceResolution + X1]),
                XAlpha);
            const double Bottom = FMath::Lerp(
                static_cast<double>(SourceValues[Y1 * SourceResolution + X0]),
                static_cast<double>(SourceValues[Y1 * SourceResolution + X1]),
                XAlpha);
            const float Value = static_cast<float>(FMath::Lerp(Top, Bottom, YAlpha));

            const int32 TargetIndex = Y * TargetResolution + X;
            OutSums[TargetIndex] += Value;
            ++OutSampleCounts[TargetIndex];
        }
    }
}
}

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
    Result.Bounds = FBox(ForceInit);
    if (Request.TileResolution < 1 || Request.TileResolution > 2048)
    {
        return Result;
    }

    Result.Bounds = ComputeTileBounds(Request);

    const int32 TileResolution = Request.TileResolution;
    const int32 VoxelCount = TileResolution * TileResolution;
    TArray<float> HeightSums;
    HeightSums.Init(0.0f, VoxelCount);
    TArray<int32> SampleCounts;
    SampleCounts.Init(0, VoxelCount);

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
            AccumulateResampledGrid(
                Packet->HeightData,
                Packet->Bounds,
                Result.Bounds,
                TileResolution,
                HeightSums,
                SampleCounts);
            continue;
        }

        if (Packet->RawData.Num() > 0)
        {
            AccumulateResampledGrid(
                Packet->RawData,
                Packet->Bounds,
                Result.Bounds,
                TileResolution,
                HeightSums,
                SampleCounts);
        }
    }

    Result.DataLoadSeconds = FPlatformTime::Seconds() - LoadStart;

    const double MeshPrepStart = FPlatformTime::Seconds();
    Result.HeightValues.Init(0.0f, VoxelCount);
    for (int32 Index = 0; Index < VoxelCount; ++Index)
    {
        if (SampleCounts[Index] > 0)
        {
            Result.HeightValues[Index] = HeightSums[Index] / SampleCounts[Index];
        }
    }
    Result.MeshPrepSeconds = FPlatformTime::Seconds() - MeshPrepStart;

    return Result;
}
