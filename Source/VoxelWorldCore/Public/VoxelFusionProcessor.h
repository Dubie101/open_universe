#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "VoxelFusionProcessor.generated.h"

class UVoxelDataPacket;

UCLASS(BlueprintType, Blueprintable)
class VOXELWORLDCORE_API UVoxelFusionProcessor : public UObject
{
    GENERATED_BODY()

public:
    UFUNCTION(BlueprintCallable, Category = "Voxel|Fusion")
    virtual UVoxelDataPacket* FusePackets(const TArray<UVoxelDataPacket*>& Packets);
};
