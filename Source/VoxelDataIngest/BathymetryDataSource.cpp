#include "BathymetryDataSource.h"
#include "VoxelDataPacket.h"
#include "VoxelDataSourceUtils.h"

UBathymetryDataSource::UBathymetryDataSource()
{
    DisplayName = NSLOCTEXT("Voxel", "BathymetrySource", "Bathymetry");
}

TFuture<UVoxelDataPacket*> UBathymetryDataSource::LoadRegionAsync(const FVoxelLoadRequest& Request)
{
    return RunLoadAsync([this, Request]() -> UVoxelDataPacket*
    {
        // Local ASCII/CSV/uncompressed TIFF depths only. BAG/NetCDF are not decoded here.
        return LoadRasterOrProcedural(
            DataPath,
            Request.WorldBounds,
            Request.TargetResolution,
            SensorType,
            DataPath,
            350.0f,
            bConvertToNegativeDepth);
    });
}

bool UBathymetryDataSource::CanProvideData(const FBox& WorldBounds) const
{
    return !DataPath.IsEmpty();
}
