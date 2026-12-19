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

/** Decode a local ASCII/CSV/uncompressed TIFF raster when present. Returns nullptr if the path is not a decoded file. */
UVoxelDataPacket* TryBuildPacketFromLocalRaster(
    const FString& DataPath,
    const FBox& Bounds,
    float Resolution,
    EVoxelSensorType SensorType,
    float VerticalScale,
    bool bInvertValues);

/**
 * Load a local raster when the path names a decoded file.
 * procedural:// keeps the labeled procedural fallback.
 * Unsupported formats (GRIB2, NetCDF, HDF5, BAG) do not pretend to decode; they fall back procedurally with an honest label.
 */
UVoxelDataPacket* LoadRasterOrProcedural(
    const FString& DataPath,
    const FBox& Bounds,
    float Resolution,
    EVoxelSensorType SensorType,
    const FString& SeedKey,
    float Amplitude,
    bool bInvertValues = false);
