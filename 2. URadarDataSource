// RadarDataSource.h
#pragma once

#include "CoreMinimal.h"
#include "VoxelDataSource.h"
#include "RadarDataSource.generated.h"

UENUM(BlueprintType)
enum class ERadarProductType : uint8
{
    GRD,        // Ground Range Detected
    SLC,        // Single Look Complex
    Coherence,
    Interferogram
};

UCLASS(Blueprintable, EditInlineNew, meta = (DisplayName = "Radar (SAR) Data Source"))
class VOXELDATAINGEST_API URadarDataSource : public UVoxelDataSourceBase
{
    GENERATED_BODY()

public:
    URadarDataSource();

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Radar")
    FString DataPath;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Radar")
    ERadarProductType ProductType = ERadarProductType::GRD;

    /** Polarization (VV, VH, HH, HV, or dual) */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Radar")
    FString Polarization = TEXT("VV");

    /** Whether to convert intensity to dB */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Radar")
    bool bConvertToDecibels = true;

    /** Optional incidence angle correction */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Radar")
    bool bApplyIncidenceCorrection = true;

    virtual TFuture<UVoxelDataPacket*> LoadRegionAsync(const FVoxelLoadRequest& Request) override;
    virtual bool CanProvideData(const FBox& WorldBounds) const override;
};