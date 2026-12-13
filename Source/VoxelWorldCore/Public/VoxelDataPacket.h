#pragma once

#include "CoreMinimal.h"
#include "VoxelDataSource.h"
#include "VoxelDataPacket.generated.h"

USTRUCT(BlueprintType)
struct FVoxelSample
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Voxel")
    FVector Position = FVector::ZeroVector;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Voxel")
    float Density = 0.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Voxel")
    float Value = 0.0f;
};

UCLASS(BlueprintType)
class VOXELWORLDCORE_API UVoxelDataPacket : public UObject
{
    GENERATED_BODY()

public:
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Voxel")
    FBox Bounds;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Voxel")
    float Resolution = 1.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Voxel")
    EVoxelSensorType SourceType = EVoxelSensorType::Custom;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Voxel")
    TArray<float> HeightData;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Voxel")
    TArray<uint8> RawData;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Voxel")
    TArray<FVoxelSample> Samples;
};
