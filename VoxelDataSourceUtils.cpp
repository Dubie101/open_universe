// VoxelDataSourceUtils.cpp
#include "VoxelDataSourceUtils.h"
#include "Async/Async.h"

TFuture<UVoxelDataPacket*> RunLoadAsync(TFunction<UVoxelDataPacket*()> LoadFunc)
{
    return Async(EAsyncExecution::ThreadPool, [LoadFunc]() -> UVoxelDataPacket*
    {
        return LoadFunc();
    });
}