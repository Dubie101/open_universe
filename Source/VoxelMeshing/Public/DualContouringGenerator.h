#pragma once

#include "CoreMinimal.h"
#include "VoxelMeshGenerator.h"
#include "DualContouringGenerator.generated.h"

/** Hermite dual contouring. Cell vertices minimize a small QEF, then crossing edges emit triangles. */
UCLASS(BlueprintType, Blueprintable)
class VOXELMESHING_API UDualContouringGenerator : public UVoxelMeshGenerator
{
    GENERATED_BODY()

public:
    virtual FVoxelExtractedMesh BuildMeshFromPacket_Implementation(const UVoxelDataPacket* Packet) override;
};
