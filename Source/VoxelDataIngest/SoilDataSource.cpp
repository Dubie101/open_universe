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
        // TODO: Replace procedural fallback with multi-layer GeoTIFF/NetCDF ingestion.
        const float LayerScale = FMath::Max(1, DepthLayers.Num()) * 10.0f;
        UVoxelDataPacket* Packet = BuildProceduralPacket(
            Request.WorldBounds,
            Request.TargetResolution,
            SensorType,
            DataPath + TargetCRS,
            LayerScale,
            false);
        return Packet;
    });
}

bool USoilDataSource::CanProvideData(const FBox& WorldBounds) const
{
    return !DataPath.IsEmpty();
}