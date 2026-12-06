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
        UVoxelDataPacket* Packet = NewObject<UVoxelDataPacket>();
        Packet->Bounds = Request.WorldBounds;
        Packet->Resolution = Request.TargetResolution;
        Packet->SourceType = SensorType;

        // TODO: Load BAG / GeoTIFF / NetCDF
        // Convert positive depths to negative Z if bConvertToNegativeDepth

        return Packet;
    });
}

bool UBathymetryDataSource::CanProvideData(const FBox& WorldBounds) const
{
    return !DataPath.IsEmpty();
}