#include "SoilDataSource.h"
#include "VoxelDataPacket.h"
#include "VoxelDataSourceUtils.h"

#include "Logic/OULocalIngest.h"
#include "Misc/Paths.h"

namespace
{
FString ResolveSoilPath(const FString& DataPath)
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

USoilDataSource::USoilDataSource()
{
    DisplayName = NSLOCTEXT("Voxel", "SoilSource", "Soil / Geology");
}

TFuture<UVoxelDataPacket*> USoilDataSource::LoadRegionAsync(const FVoxelLoadRequest& Request)
{
    return RunLoadAsync([this, Request]() -> UVoxelDataPacket*
    {
        const FString Resolved = ResolveSoilPath(DataPath);
        OULocalIngest::SoilSample Sample;
        std::string Error;
        if (OULocalIngest::LoadSoilFile(TCHAR_TO_UTF8(*Resolved), Sample, Error) && Sample.bValid)
        {
            const float LayerScale = FMath::Max(1, DepthLayers.Num()) * 10.0f;
            UVoxelDataPacket* Packet = BuildProceduralPacket(
                Request.WorldBounds,
                Request.TargetResolution,
                SensorType,
                TEXT("soil-csv-grid"),
                LayerScale,
                false);
            // Replace noise with a constant labeled modulus field from the local CSV sample.
            for (float& Value : Packet->HeightData)
            {
                Value = Sample.YoungsModulusPa / 1.0e6f;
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

        // procedural:// or undecoded GeoTIFF/NetCDF: labeled procedural fallback.
        const float LayerScale = FMath::Max(1, DepthLayers.Num()) * 10.0f;
        return BuildProceduralPacket(
            Request.WorldBounds,
            Request.TargetResolution,
            SensorType,
            DataPath + TargetCRS,
            LayerScale,
            false);
    });
}

bool USoilDataSource::CanProvideData(const FBox& WorldBounds) const
{
    return !DataPath.IsEmpty();
}
