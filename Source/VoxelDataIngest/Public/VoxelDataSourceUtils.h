#pragma once

#include "CoreMinimal.h"

class UVoxelDataPacket;

TFuture<UVoxelDataPacket*> RunLoadAsync(TFunction<UVoxelDataPacket*()> LoadFunc);
