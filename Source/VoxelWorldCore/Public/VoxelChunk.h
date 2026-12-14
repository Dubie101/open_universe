#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "VoxelDataPacket.h"
#include "VoxelExtractedMesh.h"
#include "VoxelChunk.generated.h"

UCLASS(BlueprintType)
class VOXELWORLDCORE_API UVoxelChunk : public UObject
{
    GENERATED_BODY()

public:
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Voxel")
    FIntVector ChunkCoord = FIntVector::ZeroValue;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Voxel")
    int32 LOD = 0;

    UPROPERTY(BlueprintReadOnly, Category = "Voxel")
    TObjectPtr<UVoxelDataPacket> LastPacket;

    UPROPERTY()
    TArray<TObjectPtr<UVoxelDataPacket>> SourcePackets;

    UPROPERTY(BlueprintReadOnly, Category = "Voxel")
    FVoxelExtractedMesh ExtractedMesh;
};
