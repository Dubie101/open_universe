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
        // Local ASCII/CSV/uncompressed TIFF rasters only. No reduction-to-pole product decode.
        return LoadRasterOrProcedural(
            DataPath,
            Request.WorldBounds,
            Request.TargetResolution,
            SensorType,
            DataPath + TargetCRS,
            bApplyReductionToPole ? 80.0f : 45.0f,
            false);
    });
}

bool UGeophysicalDataSource::CanProvideData(const FBox& WorldBounds) const
{
    return !DataPath.IsEmpty();
}
