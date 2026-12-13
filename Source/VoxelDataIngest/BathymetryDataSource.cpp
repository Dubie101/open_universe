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
        // TODO: Replace procedural fallback with BAG/GeoTIFF/NetCDF ingestion.
        // Convert positive depths to negative Z if bConvertToNegativeDepth.
        UVoxelDataPacket* Packet = BuildProceduralPacket(
            Request.WorldBounds,
            Request.TargetResolution,
            SensorType,
            DataPath,
            350.0f,
            bConvertToNegativeDepth);
        return Packet;
    });
}

bool UBathymetryDataSource::CanProvideData(const FBox& WorldBounds) const
{
    return !DataPath.IsEmpty();
}