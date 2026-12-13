#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "TileMapGenerator.h"
#include "RealityScanMeshExporter.generated.h"

UCLASS(BlueprintType)
class VOXELWORLDCORE_API URealityScanMeshExporter : public UObject
{
    GENERATED_BODY()

public:
    bool ExportTileAsObj(
        const FGeneratedTile& Tile,
        const FString& OutputDirectory,
        FString& OutMeshPath,
        FString& OutMetadataPath) const;
};
