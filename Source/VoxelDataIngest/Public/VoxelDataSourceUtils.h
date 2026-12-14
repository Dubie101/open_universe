#pragma once

#include "CoreMinimal.h"
#include "VoxelDataSource.h"

class UVoxelDataPacket;

TFuture<UVoxelDataPacket*> RunLoadAsync(TFunction<UVoxelDataPacket*()> LoadFunc);

UVoxelDataPacket* BuildProceduralPacket(
    const FBox& Bounds,
    float Resolution,
    EVoxelSensorType SensorType,
    const FString& SeedKey,
    float Amplitude,
    bool bInvertValues = false);
