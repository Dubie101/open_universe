#include "HyperspectralDataSource.h"
#include "VoxelDataPacket.h"
#include "VoxelDataSourceUtils.h"

UHyperspectralDataSource::UHyperspectralDataSource()
{
    DisplayName = NSLOCTEXT("Voxel", "HyperspectralSource", "Hyperspectral");
}

TFuture<UVoxelDataPacket*> UHyperspectralDataSource::LoadRegionAsync(const FVoxelLoadRequest& Request)
{
    return RunLoadAsync([this, Request]() -> UVoxelDataPacket*
    {
        UVoxelDataPacket* Packet = NewObject<UVoxelDataPacket>();
        Packet->Bounds = Request.WorldBounds;
        Packet->Resolution = Request.TargetResolution;
        Packet->SourceType = SensorType;

        // TODO: GDAL / ENVI driver
        // Load selected bands (or all)
        // Optional normalization + false-color composite generation

        return Packet;
    });
}

bool UHyperspectralDataSource::CanProvideData(const FBox& WorldBounds) const
{
    return !DataPath.IsEmpty();
}