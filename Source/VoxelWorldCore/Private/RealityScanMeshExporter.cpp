#include "RealityScanMeshExporter.h"

#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

bool URealityScanMeshExporter::ExportTileAsObj(
    const FGeneratedTile& Tile,
    const FString& OutputDirectory,
    FString& OutMeshPath,
    FString& OutMetadataPath) const
{
    const FString SanitizedOutputDirectory = FPaths::ConvertRelativePathToFull(OutputDirectory);
    IFileManager::Get().MakeDirectory(*SanitizedOutputDirectory, true);

    const FString BaseName = FString::Printf(TEXT("tile_z%d_x%d_y%d"), Tile.Coordinate.Zoom, Tile.Coordinate.X, Tile.Coordinate.Y);
    OutMeshPath = FPaths::Combine(SanitizedOutputDirectory, BaseName + TEXT(".obj"));
    OutMetadataPath = FPaths::Combine(SanitizedOutputDirectory, BaseName + TEXT(".json"));

    const int32 Resolution = FMath::Max(1, FMath::RoundToInt(FMath::Sqrt(static_cast<double>(Tile.HeightValues.Num()))));

    TArray<FString> ObjLines;
    ObjLines.Reserve(Tile.HeightValues.Num() + (Resolution * Resolution));
    ObjLines.Add(TEXT("o OpenUniverseTile"));

    for (int32 Y = 0; Y < Resolution; ++Y)
    {
        for (int32 X = 0; X < Resolution; ++X)
        {
            const int32 Index = Y * Resolution + X;
            const float Height = Tile.HeightValues.IsValidIndex(Index) ? Tile.HeightValues[Index] : 0.0f;
            ObjLines.Add(FString::Printf(TEXT("v %d %d %.6f"), X, Y, Height));
        }
    }

    for (int32 Y = 0; Y < Resolution - 1; ++Y)
    {
        for (int32 X = 0; X < Resolution - 1; ++X)
        {
            const int32 A = Y * Resolution + X + 1;
            const int32 B = A + 1;
            const int32 C = A + Resolution;
            const int32 D = C + 1;
            ObjLines.Add(FString::Printf(TEXT("f %d %d %d"), A, C, B));
            ObjLines.Add(FString::Printf(TEXT("f %d %d %d"), B, C, D));
        }
    }

    if (!FFileHelper::SaveStringArrayToFile(ObjLines, *OutMeshPath))
    {
        return false;
    }

    const FString Json = FString::Printf(
        TEXT("{\n  \"mesh\": \"%s\",\n  \"coordinateReferenceSystem\": \"%s\",\n  \"tile\": {\"z\": %d, \"x\": %d, \"y\": %d},\n  \"bounds\": {\"min\": [%.3f, %.3f, %.3f], \"max\": [%.3f, %.3f, %.3f]},\n  \"axisConvention\": \"X-right,Y-forward,Z-up\",\n  \"units\": \"meters\"\n}\n"),
        *FPaths::GetCleanFilename(OutMeshPath),
        *Tile.CoordinateReferenceSystem,
        Tile.Coordinate.Zoom,
        Tile.Coordinate.X,
        Tile.Coordinate.Y,
        Tile.Bounds.Min.X,
        Tile.Bounds.Min.Y,
        Tile.Bounds.Min.Z,
        Tile.Bounds.Max.X,
        Tile.Bounds.Max.Y,
        Tile.Bounds.Max.Z);

    return FFileHelper::SaveStringToFile(Json, *OutMetadataPath);
}
