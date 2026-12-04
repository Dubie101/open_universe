// SatelliteDataSource.h
#pragma once

#include "CoreMinimal.h"
#include "VoxelDataSource.h"
#include "SatelliteDataSource.generated.h"

UCLASS(Blueprintable, EditInlineNew, meta = (DisplayName = "Satellite Data Source"))
class VOXELDATAINGEST_API USatelliteDataSource : public UVoxelDataSourceBase
{
    GENERATED_BODY()

public:
    USatelliteDataSource();

    // -----------------------------------------------------------------
    // Configuration
    // -----------------------------------------------------------------

    /** Path or URL to the GeoTIFF / COG / STAC collection */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Satellite")
    FString DataPath;

    /** Which bands to use (e.g. "B4,B3,B2" for RGB, or "B8" for NIR) */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Satellite")
    FString BandMapping = TEXT("B4,B3,B2");

    /** Elevation source (optional DEM GeoTIFF). If empty, height comes from fusion. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Satellite")
    FString ElevationPath;

    /** Target CRS (EPSG code). Empty = keep source CRS and reproject later. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Satellite")
    FString TargetCRS = TEXT("EPSG:3857");

    /** Maximum resolution to load (meters). Lower = more detail. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Satellite")
    float MaxNativeResolution = 0.5f;

    // IVoxelDataSource
    virtual TFuture<UVoxelDataPacket*> LoadRegionAsync(const FVoxelLoadRequest& Request) override;
    virtual bool CanProvideData(const FBox& WorldBounds) const override;

protected:
    /** Internal GDAL/Rasterio loader (implemented in .cpp) */
    UVoxelDataPacket* LoadGeoTIFFRegion(const FBox& Bounds, float Resolution) const;
};