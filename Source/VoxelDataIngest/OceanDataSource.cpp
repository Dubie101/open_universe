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
        // TODO: Replace procedural fallback with NetCDF/GRIB ocean products.
        const float VariableScale = FMath::Max(1, VariablesToLoad.Num()) * (bRealtimeStreaming ? 8.0f : 5.0f);
        UVoxelDataPacket* Packet = BuildProceduralPacket(
            Request.WorldBounds,
            Request.TargetResolution,
            SensorType,
            DataPath + TargetCRS,
            VariableScale,
            false);
        return Packet;
    });
}

bool UOceanDataSource::CanProvideData(const FBox& WorldBounds) const
{
    return !DataPath.IsEmpty();
}