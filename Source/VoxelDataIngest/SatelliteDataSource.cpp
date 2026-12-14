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
    const float Resolution = FMath::Max(Request.TargetResolution, MaxNativeResolution);
    const EVoxelSensorType SourceSensorType = SensorType;
    const FString SourceKey = DataPath + BandMapping + ElevationPath + TargetCRS;
    return RunLoadAsync([Request, Resolution, SourceSensorType, SourceKey]() -> UVoxelDataPacket*
    {
        // TODO: Replace procedural fallback with real satellite band decoding.
        UVoxelDataPacket* Packet = BuildProceduralPacket(
            Request.WorldBounds,
            Resolution,
            SourceSensorType,
            SourceKey,
            55.0f,
            false);
        return Packet;
    });
}

bool USatelliteDataSource::CanProvideData(const FBox& WorldBounds) const
{
    return !DataPath.IsEmpty();
}
