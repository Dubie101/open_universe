#pragma once

// Included only from cpp files. UHT should not parse this header.

#include "Logic/OULogic.h"
#include "TileMapGenerator.h"

namespace OUSurveyBridge
{
OULogic::Observation BuildObservationFromTiles(const FGeneratedTile& Elevation, const FGeneratedTile* Satellite, bool bCalibration);
}
