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
        // Local single-band ASCII/CSV/uncompressed TIFF only. ENVI/GDAL cubes are not decoded here.
        return LoadRasterOrProcedural(
            DataPath,
            Request.WorldBounds,
            Request.TargetResolution,
            SensorType,
            DataPath + TargetCRS,
            FMath::Max(1, BandsToLoad.Num()) * (bNormalizeBands ? 12.0f : 20.0f),
            false);
    });
}

bool UHyperspectralDataSource::CanProvideData(const FBox& WorldBounds) const
{
    return !DataPath.IsEmpty();
}
