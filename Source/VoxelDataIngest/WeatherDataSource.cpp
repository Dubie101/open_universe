#include "WeatherDataSource.h"

#include "VoxelDataPacket.h"
#include "VoxelDataSourceUtils.h"

UWeatherDataSource::UWeatherDataSource()
{
    SensorType = EVoxelSensorType::Custom;
    DisplayName = NSLOCTEXT("Voxel", "WeatherSource", "Weather / Atmosphere");
}

TFuture<UVoxelDataPacket*> UWeatherDataSource::LoadRegionAsync(const FVoxelLoadRequest& Request)
{
    return RunLoadAsync([this, Request]() -> UVoxelDataPacket*
    {
        // TODO: Replace procedural fallback with GRIB2/NetCDF/HDF5 decoding.
        const float VariableScale = FMath::Max(1, VariablesToLoad.Num()) * (bTrilinearInterpolation ? 7.5f : 5.0f);
        UVoxelDataPacket* Packet = BuildProceduralPacket(
            Request.WorldBounds,
            Request.TargetResolution,
            SensorType,
            DataPath + LexToString(static_cast<uint8>(Format)),
            VariableScale,
            false);
        return Packet;
    });
}

bool UWeatherDataSource::CanProvideData(const FBox& WorldBounds) const
{
    return !DataPath.IsEmpty();
}

void UWeatherDataSource::ForceRefresh()
{
    bUseLatestAvailable = true;
}
