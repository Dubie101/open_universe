#pragma once

#include "CoreMinimal.h"
#include "VoxelExtractedMesh.h"
#include "VoxelTextureAssembler.generated.h"

class UVoxelDataPacket;

USTRUCT(BlueprintType)
struct VOXELMESHING_API FVoxelMaterialLayer
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Voxel|Texture")
    FString Name;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Voxel|Texture")
    FLinearColor Tint = FLinearColor::White;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Voxel|Texture")
    float MinValue = 0.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Voxel|Texture")
    float MaxValue = 0.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Voxel|Texture")
    float Coverage = 0.0f;
};

/** Builds inspectable multi-spectral layer descriptors from a packet value distribution. */
UCLASS(BlueprintType)
class VOXELMESHING_API UVoxelTextureAssembler : public UObject
{
    GENERATED_BODY()

public:
    UFUNCTION(BlueprintCallable, Category = "Voxel|Texture")
    TArray<FVoxelMaterialLayer> AssembleLayers(const UVoxelDataPacket* Packet) const;

    UFUNCTION(BlueprintCallable, Category = "Voxel|Texture")
    FVoxelExtractedMesh ApplyLayers(const UVoxelDataPacket* Packet, FVoxelExtractedMesh Mesh) const;
};
