#include "ElevationDataSource.h"
#include "VoxelDataPacket.h"
#include "VoxelDataSourceUtils.h"

UElevationDataSource::UElevationDataSource()
{
    SensorType = EVoxelSensorType::Custom;
    DisplayName = NSLOCTEXT("Voxel", "ElevationSource", "Elevation (DEM/DSM/DTM)");
}

TFuture<UVoxelDataPacket*> UElevationDataSource::LoadRegionAsync(const FVoxelLoadRequest& Request)
{
    return RunLoadAsync([this, Request]() -> UVoxelDataPacket*
    {
        return LoadGeoTIFFRegion(Request.WorldBounds, Request.TargetResolution);
    });
}

bool UElevationDataSource::CanProvideData(const FBox& WorldBounds) const
{
    return !DataPath.IsEmpty();
}

UVoxelDataPacket* UElevationDataSource::LoadGeoTIFFRegion(const FBox& Bounds, float Resolution) const
{
    // TODO: GDAL open + read
    // 1. GDALOpen(DataPath)
    // 2. Reproject / warp to TargetCRS if needed
    // 3. Read window that covers Bounds at desired Resolution
    // 4. Apply NoData handling + VerticalScale
    // 5. Pack into UVoxelDataPacket

    UVoxelDataPacket* Packet = NewObject<UVoxelDataPacket>();
    Packet->Bounds = Bounds;
    Packet->Resolution = Resolution;
    Packet->SourceType = SensorType;

    // Packet->HeightData = ...
    // Packet->bIsElevation = true;

    return Packet;
}