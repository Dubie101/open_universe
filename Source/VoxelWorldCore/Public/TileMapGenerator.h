#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "VoxelDataSource.h"
#include "TileMapGenerator.generated.h"

class UVoxelDataPacket;

USTRUCT(BlueprintType)
struct FTileCoordinate
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tiles")
    int32 X = 0;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tiles")
    int32 Y = 0;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tiles")
    int32 Zoom = 0;
};

USTRUCT(BlueprintType)
struct FTileGenerationRequest
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tiles")
    FTileCoordinate Coordinate;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tiles")
    FString CoordinateReferenceSystem = TEXT("EPSG:3857");

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tiles")
    float MetersPerVoxel = 1.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tiles", meta = (ClampMin = "1", ClampMax = "2048", ToolTip = "Samples per side (1-2048). Invalid values return an empty tile."))
    int32 TileResolution = 128;
};

USTRUCT(BlueprintType)
struct FGeneratedTile
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tiles")
    FTileCoordinate Coordinate;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tiles")
    FString CoordinateReferenceSystem;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tiles")
    FBox Bounds;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tiles")
    TArray<float> HeightValues;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tiles")
    TArray<FString> SourceLabels;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tiles")
    double DataLoadSeconds = 0.0;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tiles")
    double MeshPrepSeconds = 0.0;
};

UCLASS(BlueprintType)
class VOXELWORLDCORE_API UTileMapGenerator : public UObject
{
    GENERATED_BODY()

public:
    FGeneratedTile GenerateTile(const FTileGenerationRequest& Request, const TArray<TScriptInterface<IVoxelDataSource>>& Sources) const;

private:
    static FBox ComputeTileBounds(const FTileGenerationRequest& Request);
};
