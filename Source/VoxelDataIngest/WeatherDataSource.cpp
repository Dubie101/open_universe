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
        UVoxelDataPacket* Packet = NewObject<UVoxelDataPacket>();
        Packet->Bounds = Request.WorldBounds;
        Packet->Resolution = Request.TargetResolution;
        Packet->SourceType = SensorType;

        // TODO: Decode GRIB2/NetCDF fields into voxel channels.

        return Packet;
    });
}

bool UWeatherDataSource::CanProvideData(const FBox& WorldBounds) const
{
    return !DataPath.IsEmpty();
}

void UWeatherDataSource::ForceRefresh()
{
    if (!bRealtimeStreaming)
    {
        return;
    }

    // TODO: Trigger refresh of realtime weather dataset.
}
