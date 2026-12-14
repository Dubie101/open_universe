#include "RealityScanMeshExporter.h"

#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace
{
    FString EscapeJson(const FString& Value)
    {
        FString Escaped = Value;
        Escaped.ReplaceInline(TEXT("\\"), TEXT("\\\\"));
        Escaped.ReplaceInline(TEXT("\""), TEXT("\\\""));
        return Escaped;
    }

    bool PrepareTileOutput(const FString& OutputDirectory, const FTileCoordinate& Coordinate, FString& OutMeshPath, FString& OutMetadataPath)
    {
        const FString SanitizedOutputDirectory = FPaths::ConvertRelativePathToFull(OutputDirectory);
        IFileManager::Get().MakeDirectory(*SanitizedOutputDirectory, true);
        const FString BaseName = FString::Printf(TEXT("tile_z%d_x%d_y%d"), Coordinate.Zoom, Coordinate.X, Coordinate.Y);
        OutMeshPath = FPaths::Combine(SanitizedOutputDirectory, BaseName + TEXT(".obj"));
        OutMetadataPath = FPaths::Combine(SanitizedOutputDirectory, BaseName + TEXT(".json"));
        return true;
    }
}

bool URealityScanMeshExporter::ExportTileAsObj(
    const FGeneratedTile& Tile,
    const FString& OutputDirectory,
    FString& OutMeshPath,
    FString& OutMetadataPath) const
{
    PrepareTileOutput(OutputDirectory, Tile.Coordinate, OutMeshPath, OutMetadataPath);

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

bool URealityScanMeshExporter::ExportExtractedMesh(
    const FGeneratedTile& Tile,
    const FVoxelExtractedMesh& Mesh,
    const FString& OutputDirectory,
    FString& OutMeshPath,
    FString& OutMetadataPath) const
{
    if (!Mesh.HasTriangles())
    {
        return false;
    }

    PrepareTileOutput(OutputDirectory, Tile.Coordinate, OutMeshPath, OutMetadataPath);

    const bool bWriteAttributes = Mesh.UVs.Num() == Mesh.Vertices.Num() && Mesh.Normals.Num() == Mesh.Vertices.Num();
    TArray<FString> ObjLines;
    ObjLines.Reserve(Mesh.Vertices.Num() * (bWriteAttributes ? 3 : 1) + Mesh.Triangles.Num() / 3 + 1);
    ObjLines.Add(FString::Printf(TEXT("o OpenUniverseTile_%s"), *Mesh.GeneratorName));

    for (const FVector& Vertex : Mesh.Vertices)
    {
        ObjLines.Add(FString::Printf(TEXT("v %.6f %.6f %.6f"), Vertex.X, Vertex.Y, Vertex.Z));
    }
    if (bWriteAttributes)
    {
        for (const FVector2D& UV : Mesh.UVs)
        {
            ObjLines.Add(FString::Printf(TEXT("vt %.6f %.6f"), UV.X, UV.Y));
        }
        for (const FVector& Normal : Mesh.Normals)
        {
            ObjLines.Add(FString::Printf(TEXT("vn %.6f %.6f %.6f"), Normal.X, Normal.Y, Normal.Z));
        }
    }

    for (int32 Index = 0; Index + 2 < Mesh.Triangles.Num(); Index += 3)
    {
        const int32 A = Mesh.Triangles[Index] + 1;
        const int32 B = Mesh.Triangles[Index + 1] + 1;
        const int32 C = Mesh.Triangles[Index + 2] + 1;
        if (bWriteAttributes)
        {
            ObjLines.Add(FString::Printf(TEXT("f %d/%d/%d %d/%d/%d %d/%d/%d"), A, A, A, B, B, B, C, C, C));
        }
        else
        {
            ObjLines.Add(FString::Printf(TEXT("f %d %d %d"), A, B, C));
        }
    }

    if (!FFileHelper::SaveStringArrayToFile(ObjLines, *OutMeshPath))
    {
        return false;
    }

    const FString Json = FString::Printf(
        TEXT("{\n  \"mesh\": \"%s\",\n  \"generator\": \"%s\",\n  \"vertexCount\": %d,\n  \"triangleCount\": %d,\n  \"coordinateReferenceSystem\": \"%s\",\n  \"tile\": {\"z\": %d, \"x\": %d, \"y\": %d},\n  \"bounds\": {\"min\": [%.3f, %.3f, %.3f], \"max\": [%.3f, %.3f, %.3f]},\n  \"axisConvention\": \"X-right,Y-forward,Z-up\",\n  \"units\": \"meters\"\n}\n"),
        *EscapeJson(FPaths::GetCleanFilename(OutMeshPath)),
        *EscapeJson(Mesh.GeneratorName),
        Mesh.Vertices.Num(),
        Mesh.Triangles.Num() / 3,
        *EscapeJson(Tile.CoordinateReferenceSystem),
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
