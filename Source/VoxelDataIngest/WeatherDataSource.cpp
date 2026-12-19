#include "WeatherDataSource.h"

#include "Logic/OULocalIngest.h"
#include "Misc/Paths.h"
#include "VoxelDataPacket.h"
#include "VoxelDataSourceUtils.h"

namespace
{
FString ResolveWeatherPath(const FString& DataPath)
{
    if (DataPath.IsEmpty() || DataPath.StartsWith(TEXT("procedural://")))
    {
        return DataPath;
    }
    if (FPaths::FileExists(DataPath))
    {
        return DataPath;
    }
    const FString ProjectRelative = FPaths::ConvertRelativePathToFull(FPaths::ProjectDir() / DataPath);
    return FPaths::FileExists(ProjectRelative) ? ProjectRelative : DataPath;
}
}

UWeatherDataSource::UWeatherDataSource()
{
    SensorType = EVoxelSensorType::Custom;
    DisplayName = NSLOCTEXT("Voxel", "WeatherSource", "Weather / Atmosphere");
}

TFuture<UVoxelDataPacket*> UWeatherDataSource::LoadRegionAsync(const FVoxelLoadRequest& Request)
{
    return RunLoadAsync([this, Request]() -> UVoxelDataPacket*
    {
        const FString Resolved = ResolveWeatherPath(DataPath);
        OULocalIngest::WeatherSample Sample;
        std::string Error;
        if (OULocalIngest::LoadWeatherFile(TCHAR_TO_UTF8(*Resolved), Sample, Error) && Sample.bValid)
        {
            const float VariableScale = FMath::Max(1, VariablesToLoad.Num()) * (bTrilinearInterpolation ? 7.5f : 5.0f);
            UVoxelDataPacket* Packet = BuildProceduralPacket(
                Request.WorldBounds,
                Request.TargetResolution,
                SensorType,
                TEXT("weather-csv-grid"),
                VariableScale,
                false);
            for (float& Value : Packet->HeightData)
            {
                Value = Sample.TemperatureK;
            }
            return Packet;
        }

        if (UVoxelDataPacket* Local = TryBuildPacketFromLocalRaster(
                DataPath,
                Request.WorldBounds,
                Request.TargetResolution,
                SensorType,
                1.0f,
                false))
        {
            return Local;
        }

        // GRIB2/NetCDF/HDF5 are not decoded here. procedural:// keeps the labeled fallback.
        const float VariableScale = FMath::Max(1, VariablesToLoad.Num()) * (bTrilinearInterpolation ? 7.5f : 5.0f);
        return BuildProceduralPacket(
            Request.WorldBounds,
            Request.TargetResolution,
            SensorType,
            DataPath + LexToString(static_cast<uint8>(Format)),
            VariableScale,
            false);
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
