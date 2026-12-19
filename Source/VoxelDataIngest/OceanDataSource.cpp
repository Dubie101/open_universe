#include "OceanDataSource.h"
#include "VoxelDataPacket.h"
#include "VoxelDataSourceUtils.h"

UOceanDataSource::UOceanDataSource()
{
    DisplayName = NSLOCTEXT("Voxel", "OceanSource", "Ocean / Sea Surface");
}

TFuture<UVoxelDataPacket*> UOceanDataSource::LoadRegionAsync(const FVoxelLoadRequest& Request)
{
    return RunLoadAsync([this, Request]() -> UVoxelDataPacket*
    {
        // Local ASCII/CSV/uncompressed TIFF only. NetCDF/GRIB ocean products are not decoded here.
        return LoadRasterOrProcedural(
            DataPath,
            Request.WorldBounds,
            Request.TargetResolution,
            SensorType,
            DataPath + TargetCRS,
            FMath::Max(1, VariablesToLoad.Num()) * (bRealtimeStreaming ? 8.0f : 5.0f),
            false);
    });
}

bool UOceanDataSource::CanProvideData(const FBox& WorldBounds) const
{
    return !DataPath.IsEmpty();
}
