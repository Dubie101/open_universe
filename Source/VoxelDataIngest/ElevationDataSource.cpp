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
    // Reads local ESRI ASCII Grid, CSV raster, or uncompressed TIFF/GeoTIFF.
    // Does not link GDAL and does not reproject. procedural:// keeps the labeled fallback.
    if (UVoxelDataPacket* Local = TryBuildPacketFromLocalRaster(
            DataPath,
            Bounds,
            Resolution,
            SensorType,
            FMath::Max(0.0f, VerticalScale),
            false))
    {
        if (bFillNoData)
        {
            for (float& Value : Local->HeightData)
            {
                if (FMath::IsNearlyEqual(Value, NoDataValue, 0.001f))
                {
                    Value = 0.0f;
                }
            }
        }
        return Local;
    }

    UVoxelDataPacket* Packet = BuildProceduralPacket(
        Bounds,
        Resolution,
        SensorType,
        DataPath + TargetCRS + LexToString(static_cast<uint8>(ElevationType)),
        FMath::Max(1.0f, VerticalScale) * 120.0f,
        false);
    if (!bFillNoData)
    {
        return Packet;
    }

    for (float& Value : Packet->HeightData)
    {
        if (FMath::IsNearlyEqual(Value, NoDataValue, 0.001f))
        {
            Value = 0.0f;
        }
    }
    return Packet;
}
