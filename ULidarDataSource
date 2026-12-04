 // LidarDataSource.h
#pragma once

#include "CoreMinimal.h"
#include "VoxelDataSource.h"
#include "LidarDataSource.generated.h"

UENUM(BlueprintType)
enum class ELidarFormat : uint8
{
    LAS,
    LAZ,
    E57,
    PCD,
    CustomBinary
};

UCLASS(Blueprintable, EditInlineNew, meta = (DisplayName = "LiDAR Data Source"))
class VOXELDATAINGEST_API ULidarDataSource : public UVoxelDataSourceBase
{
    GENERATED_BODY()

public:
    ULidarDataSource();

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "LiDAR")
    FString DataPath;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "LiDAR")
    ELidarFormat Format = ELidarFormat::LAZ;

    /** Classification filter (e.g. only ground + buildings). Empty = all points. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "LiDAR")
    TArray<int32> ClassificationFilter;

    /** Maximum point density to keep (points per m²). 0 = no limit. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "LiDAR")
    float MaxPointDensity = 0.0f;

    /** Whether to store intensity as a secondary voxel channel */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "LiDAR")
    bool bIncludeIntensity = true;

    /** Whether to store RGB if present in the point cloud */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "LiDAR")
    bool bIncludeColor = true;

    virtual TFuture<UVoxelDataPacket*> LoadRegionAsync(const FVoxelLoadRequest& Request) override;
    virtual bool CanProvideData(const FBox& WorldBounds) const override;

protected:
    /** PDAL-based loader (implemented in .cpp) */
    UVoxelDataPacket* LoadPointCloudRegion(const FBox& Bounds, float Resolution) const;
};