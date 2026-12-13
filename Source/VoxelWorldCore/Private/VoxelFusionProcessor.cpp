#include "VoxelFusionProcessor.h"

#include "VoxelDataPacket.h"

UVoxelDataPacket* UVoxelFusionProcessor::FusePackets(const TArray<UVoxelDataPacket*>& Packets)
{
    if (Packets.Num() == 0)
    {
        return nullptr;
    }

    return Packets[0];
}
