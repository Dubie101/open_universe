#include "SatelliteDataSource.h"

#include "VoxelDataPacket.h"
#include "VoxelDataSourceUtils.h"

USatelliteDataSource::USatelliteDataSource()
{
    SensorType = EVoxelSensorType::Satellite;
    DisplayName = NSLOCTEXT("Voxel", "SatelliteSource", "Satellite Data Source");
}

TFuture<UVoxelDataPacket*> USatelliteDataSource::LoadRegionAsync(const FVoxelLoadRequest& Request)
{
    return RunLoadAsync([this, Request]() -> UVoxelDataPacket*
    {
        // Local ASCII/CSV/uncompressed TIFF only. This loader does not decode satellite product bands.
        return LoadRasterOrProcedural(
            DataPath,
            Request.WorldBounds,
            FMath::Max(Request.TargetResolution, MaxNativeResolution),
            SensorType,
            DataPath + BandMapping + ElevationPath + TargetCRS,
            55.0f,
            false);
    });
}

bool USatelliteDataSource::CanProvideData(const FBox& WorldBounds) const
{
    return !DataPath.IsEmpty();
}
