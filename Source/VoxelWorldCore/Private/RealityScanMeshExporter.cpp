#include "RealityScanMeshExporter.h"

#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonSerializer.h"

bool URealityScanMeshExporter::ExportTileAsObj(
    const FGeneratedTile& Tile,
    const FString& OutputDirectory,
    FString& OutMeshPath,
    FString& OutMetadataPath) const
{
    OutMeshPath.Reset();
    OutMetadataPath.Reset();
    const int32 Resolution = FMath::RoundToInt(FMath::Sqrt(static_cast<double>(Tile.HeightValues.Num())));
    if (!Tile.Bounds.IsValid || Resolution <= 0
        || static_cast<int64>(Resolution) * Resolution != Tile.HeightValues.Num())
    {
        return false;
    }

    const FString SanitizedOutputDirectory = FPaths::ConvertRelativePathToFull(OutputDirectory);
    IFileManager::Get().MakeDirectory(*SanitizedOutputDirectory, true);

    const FString BaseName = FString::Printf(TEXT("tile_z%d_x%d_y%d"), Tile.Coordinate.Zoom, Tile.Coordinate.X, Tile.Coordinate.Y);
    OutMeshPath = FPaths::Combine(SanitizedOutputDirectory, BaseName + TEXT(".obj"));
    OutMetadataPath = FPaths::Combine(SanitizedOutputDirectory, BaseName + TEXT(".json"));

    TArray<FString> ObjLines;
    ObjLines.Reserve(Tile.HeightValues.Num() + (Resolution * Resolution));
    ObjLines.Add(TEXT("o OpenUniverseTile"));

    for (int32 Y = 0; Y < Resolution; ++Y)
    {
        const double V = Resolution > 1
            ? static_cast<double>(Y) / (Resolution - 1)
            : 0.5;
        const double WorldY = FMath::Lerp(Tile.Bounds.Min.Y, Tile.Bounds.Max.Y, V);
        for (int32 X = 0; X < Resolution; ++X)
        {
            const double U = Resolution > 1
                ? static_cast<double>(X) / (Resolution - 1)
                : 0.5;
            const double WorldX = FMath::Lerp(Tile.Bounds.Min.X, Tile.Bounds.Max.X, U);
            const int32 Index = Y * Resolution + X;
            const float Height = Tile.HeightValues.IsValidIndex(Index) ? Tile.HeightValues[Index] : 0.0f;
            ObjLines.Add(FString::Printf(TEXT("v %.6f %.6f %.6f"), WorldX, WorldY, Height));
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
            ObjLines.Add(FString::Printf(TEXT("f %d %d %d"), A, B, C));
            ObjLines.Add(FString::Printf(TEXT("f %d %d %d"), B, D, C));
        }
    }

    if (!FFileHelper::SaveStringArrayToFile(ObjLines, *OutMeshPath))
    {
        return false;
    }

    auto MakeVectorArray = [](const FVector& Value)
    {
        TArray<TSharedPtr<FJsonValue>> Components;
        Components.Add(MakeShared<FJsonValueNumber>(Value.X));
        Components.Add(MakeShared<FJsonValueNumber>(Value.Y));
        Components.Add(MakeShared<FJsonValueNumber>(Value.Z));
        return Components;
    };

    TSharedRef<FJsonObject> TileMetadata = MakeShared<FJsonObject>();
    TileMetadata->SetNumberField(TEXT("z"), Tile.Coordinate.Zoom);
    TileMetadata->SetNumberField(TEXT("x"), Tile.Coordinate.X);
    TileMetadata->SetNumberField(TEXT("y"), Tile.Coordinate.Y);

    TSharedRef<FJsonObject> BoundsMetadata = MakeShared<FJsonObject>();
    BoundsMetadata->SetArrayField(TEXT("min"), MakeVectorArray(Tile.Bounds.Min));
    BoundsMetadata->SetArrayField(TEXT("max"), MakeVectorArray(Tile.Bounds.Max));

    TSharedRef<FJsonObject> Metadata = MakeShared<FJsonObject>();
    Metadata->SetStringField(TEXT("mesh"), FPaths::GetCleanFilename(OutMeshPath));
    Metadata->SetStringField(TEXT("coordinateReferenceSystem"), Tile.CoordinateReferenceSystem);
    Metadata->SetObjectField(TEXT("tile"), TileMetadata);
    Metadata->SetObjectField(TEXT("bounds"), BoundsMetadata);
    Metadata->SetStringField(TEXT("axisConvention"), TEXT("X-right,Y-forward,Z-up"));
    Metadata->SetStringField(TEXT("units"), TEXT("meters"));

    FString Json;
    const TSharedRef<TJsonWriter<>> Writer = TJsonWriterFactory<>::Create(&Json);
    if (!FJsonSerializer::Serialize(Metadata, Writer))
    {
        return false;
    }

    return FFileHelper::SaveStringToFile(Json, *OutMetadataPath);
}
