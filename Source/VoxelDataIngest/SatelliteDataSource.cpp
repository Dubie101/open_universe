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
        UVoxelDataPacket* Packet = NewObject<UVoxelDataPacket>();
        Packet->Bounds = Request.WorldBounds;
        Packet->Resolution = FMath::Max(Request.TargetResolution, MaxNativeResolution);
        Packet->SourceType = SensorType;

        // TODO: Decode selected satellite bands and fuse with optional elevation source.

        return Packet;
    });
}

bool USatelliteDataSource::CanProvideData(const FBox& WorldBounds) const
{
    return !DataPath.IsEmpty();
}
