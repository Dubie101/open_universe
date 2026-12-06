#include "GeophysicalDataSource.h"
#include "VoxelDataPacket.h"
#include "VoxelDataSourceUtils.h"

UGeophysicalDataSource::UGeophysicalDataSource()
{
    DisplayName = NSLOCTEXT("Voxel", "GeophysicalSource", "Geophysical (Magnetic / Gravity)");
}

TFuture<UVoxelDataPacket*> UGeophysicalDataSource::LoadRegionAsync(const FVoxelLoadRequest& Request)
{
    return RunLoadAsync([this, Request]() -> UVoxelDataPacket*
    {
        UVoxelDataPacket* Packet = NewObject<UVoxelDataPacket>();
        Packet->Bounds = Request.WorldBounds;
        Packet->Resolution = Request.TargetResolution;
        Packet->SourceType = SensorType;

        // TODO: Load magnetic / gravity grids
        // Optional Reduction-to-Pole processing

        return Packet;
    });
}

bool UGeophysicalDataSource::CanProvideData(const FBox& WorldBounds) const
{
    return !DataPath.IsEmpty();
}