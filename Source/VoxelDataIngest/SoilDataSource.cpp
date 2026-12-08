#include "SoilDataSource.h"
#include "VoxelDataPacket.h"
#include "VoxelDataSourceUtils.h"

USoilDataSource::USoilDataSource()
{
    DisplayName = NSLOCTEXT("Voxel", "SoilSource", "Soil / Geology");
}

TFuture<UVoxelDataPacket*> USoilDataSource::LoadRegionAsync(const FVoxelLoadRequest& Request)
{
    return RunLoadAsync([this, Request]() -> UVoxelDataPacket*
    {
        UVoxelDataPacket* Packet = NewObject<UVoxelDataPacket>();
        Packet->Bounds = Request.WorldBounds;
        Packet->Resolution = Request.TargetResolution;
        Packet->SourceType = SensorType;

        // TODO: Multi-layer GeoTIFF or NetCDF
        // Each DepthLayer becomes a separate vertical slice or channel

        return Packet;
    });
}

bool USoilDataSource::CanProvideData(const FBox& WorldBounds) const
{
    return !DataPath.IsEmpty();
}