#pragma once

#include "CoreMinimal.h"
#include "VoxelMeshGenerator.h"
#include "SurfaceNetsGenerator.generated.h"

/** Naive surface nets. One vertex per boundary cell, placed at the average edge intersection. */
UCLASS(BlueprintType, Blueprintable)
class VOXELMESHING_API USurfaceNetsGenerator : public UVoxelMeshGenerator
{
    GENERATED_BODY()

public:
    virtual FVoxelExtractedMesh BuildMeshFromPacket_Implementation(const UVoxelDataPacket* Packet) override;
};
