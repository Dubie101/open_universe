// InfraredDataSource.h
#pragma once

#include "CoreMinimal.h"
#include "VoxelDataSource.h"
#include "InfraredDataSource.generated.h"

UCLASS(Blueprintable, EditInlineNew, meta = (DisplayName = "Infrared / Thermal Data Source"))
class VOXELDATAINGEST_API UInfraredDataSource : public UVoxelDataSourceBase
{
    GENERATED_BODY()

public:
    UInfraredDataSource();

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Infrared")
    FString DataPath;

    /** Band index or name inside the file (many IR products are multi-band) */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Infrared")
    FString BandIdentifier = TEXT("1");

    /** Temperature unit conversion */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Infrared")
    bool bConvertToCelsius = true;

    /** Minimum / Maximum temperature for normalization (optional) */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Infrared")
    float MinTemperature = -40.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Infrared")
    float MaxTemperature = 80.0f;

    /** Whether this layer should drive emissive in the final material */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Infrared")
    bool bUseAsEmissive = true;

    virtual TFuture<UVoxelDataPacket*> LoadRegionAsync(const FVoxelLoadRequest& Request) override;
    virtual bool CanProvideData(const FBox& WorldBounds) const override;
};