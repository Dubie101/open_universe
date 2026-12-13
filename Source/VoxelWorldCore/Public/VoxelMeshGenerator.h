#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "VoxelMeshGenerator.generated.h"

class UVoxelDataPacket;

UCLASS(Abstract, BlueprintType, Blueprintable)
class VOXELWORLDCORE_API UVoxelMeshGenerator : public UObject
{
    GENERATED_BODY()

public:
    UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Voxel|Meshing")
    void BuildMeshFromPacket(const UVoxelDataPacket* Packet);
};
