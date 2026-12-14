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
        // TODO: Replace procedural fallback with GDAL/ENVI band loading.
        const float BandScale = FMath::Max(1, BandsToLoad.Num()) * (bNormalizeBands ? 12.0f : 20.0f);
        UVoxelDataPacket* Packet = BuildProceduralPacket(
            Request.WorldBounds,
            Request.TargetResolution,
            SensorType,
            DataPath + TargetCRS,
            BandScale,
            false);
        return Packet;
    });
}

bool UHyperspectralDataSource::CanProvideData(const FBox& WorldBounds) const
{
    return !DataPath.IsEmpty();
}