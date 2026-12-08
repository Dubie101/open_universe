// WeatherDataSource.h
#pragma once

#include "CoreMinimal.h"
#include "VoxelDataSource.h"
#include "WeatherDataSource.generated.h"

UENUM(BlueprintType)
enum class EWeatherVariable : uint8
{
    Temperature,          // 2m or volumetric temperature (°C or K)
    Humidity,             // Relative humidity %
    Pressure,             // Atmospheric pressure
    WindU,                // East-west wind component
    WindV,                // North-south wind component
    WindW,                // Vertical wind component
    Precipitation,        // Rain / snow rate
    CloudCover,           // Total cloud cover or layer
    CloudWater,           // Cloud liquid/ice water content
    Visibility,
    RadarReflectivity,    // Weather radar (dBZ)
    Custom
};

UENUM(BlueprintType)
enum class EWeatherDataFormat : uint8
{
    GRIB2,
    NetCDF,
    HDF5,
    CustomBinary,
    RealtimeAPI          // e.g. Open-Meteo, NOAA, ECMWF API
};

/**
 * Weather / Atmospheric data source.
 * Supports both static forecast files and live streaming weather.
 * Designed to drive volumetric effects (fog, clouds, precipitation, wind) 
 * inside the voxel world.
 */
UCLASS(Blueprintable, EditInlineNew, meta = (DisplayName = "Weather / Atmosphere Data Source"))
class VOXELDATAINGEST_API UWeatherDataSource : public UVoxelDataSourceBase
{
    GENERATED_BODY()

public:
    UWeatherDataSource();

    // -----------------------------------------------------------------
    // Configuration
    // -----------------------------------------------------------------

    /** Path to GRIB2 / NetCDF file or base URL for realtime API */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weather")
    FString DataPath;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weather")
    EWeatherDataFormat Format = EWeatherDataFormat::GRIB2;

    /** Which atmospheric variables to extract */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weather")
    TArray<EWeatherVariable> VariablesToLoad;

    /** Vertical levels to include (pressure levels or height above ground) */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weather")
    TArray<float> VerticalLevels;          // e.g. 1000, 850, 700, 500 hPa or meters

    /** Time selection */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weather|Time")
    bool bUseLatestAvailable = true;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weather|Time", meta = (EditCondition = "!bUseLatestAvailable"))
    FDateTime SpecificForecastTime;

    /** How far into the future to load (hours) when using forecasts */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weather|Time")
    float ForecastHorizonHours = 24.0f;

    /** Whether this source should continuously update (realtime mode) */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weather|Realtime")
    bool bRealtimeStreaming = false;

    /** Update frequency in seconds when in realtime mode */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weather|Realtime", meta = (EditCondition = "bRealtimeStreaming"))
    float UpdateIntervalSeconds = 300.0f;   // 5 minutes default

    /** Spatial interpolation method when resampling to voxel grid */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weather")
    bool bTrilinearInterpolation = true;

    // -----------------------------------------------------------------
    // IVoxelDataSource Interface
    // -----------------------------------------------------------------

    virtual TFuture<UVoxelDataPacket*> LoadRegionAsync(const FVoxelLoadRequest& Request) override;
    virtual bool CanProvideData(const FBox& WorldBounds) const override;

    /** Force an immediate refresh (useful for realtime) */
    UFUNCTION(BlueprintCallable, Category = "Weather")
    void ForceRefresh();

protected:
    /** Internal loader (GDAL / netCDF-c / eccodes implementation in .cpp) */
    UVoxelDataPacket* LoadWeatherRegion(const FBox& Bounds, float Resolution, const FDateTime& Time) const;

    /** Realtime polling handle */
    FTimerHandle RealtimeTimerHandle;
};