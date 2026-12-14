#pragma once

#include "CoreMinimal.h"
#include "VoxelMeshGenerator.h"
#include "HeightfieldMeshGenerator.generated.h"

/** Default extractor. Triangulates a packet height grid in world space. */
UCLASS(BlueprintType, Blueprintable)
class VOXELWORLDCORE_API UHeightfieldMeshGenerator : public UVoxelMeshGenerator
{
    GENERATED_BODY()
};
