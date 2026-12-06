// SoilDataSource.h
#pragma once

#include "CoreMinimal.h"
#include "VoxelDataSource.h"
#include "SoilDataSource.generated.h"

UENUM(BlueprintType)
enum class ESoilProperty : uint8
{
    SoilType,
    TextureClass,          // sand / silt / clay
    OrganicCarbon,
    Moisture,
    pH,
    BulkDensity,
    GeologyUnit,
    Custom
};

UCLASS(Blueprintable, EditInlineNew, meta = (DisplayName = "Soil / Geology"))
class VOXELDATAINGEST_API USoilDataSource : public UVoxelDataSourceBase
{
    GENERATED_BODY()

public:
    USoilDataSource();

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Soil")
    FString DataPath;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Soil")
    TArray<ESoilProperty> PropertiesToLoad;

    /** Depth layers in cm (e.g. 0-5, 5-15, 15-30, 30-60, 60-100) */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Soil")
    TArray<FVector2D> DepthLayers;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Soil")
    FString TargetCRS = TEXT("EPSG:3857");

    virtual TFuture<UVoxelDataPacket*> LoadRegionAsync(const FVoxelLoadRequest& Request) override;
    virtual bool CanProvideData(const FBox& WorldBounds) const override;
};