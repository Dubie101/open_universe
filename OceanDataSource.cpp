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
        UVoxelDataPacket* Packet = NewObject<UVoxelDataPacket>();
        Packet->Bounds = Request.WorldBounds;
        Packet->Resolution = Request.TargetResolution;
        Packet->SourceType = SensorType;

        // TODO: NetCDF / GRIB ocean products
        // SST, currents, waves, chlorophyll, etc.

        return Packet;
    });
}

bool UOceanDataSource::CanProvideData(const FBox& WorldBounds) const
{
    return !DataPath.IsEmpty();
}