#pragma once

#include "game/BuildingType.h"
#include "game/MapUtils.h"

namespace Rival {

class PathfindingMap;

/**
 * The tiles occupied by a building.
 *
 * Walls only occupy a single tile, so all corners are the same.
 */
struct BuildingFootprint
{
    MapNode north;
    MapNode east;
    MapNode south;
    MapNode west;
};

namespace BuildingUtils {

/**
 * Gets the tiles that would be occupied by a building at the given position.
 *
 * Some of these tiles may lie outside the map.
 */
BuildingFootprint getFootprint(BuildingType buildingType, const MapNode& pos);

/** Determines if a tile is clear for building placement. */
bool isTileClear(const MapNode& tile, const PathfindingMap& map);

/** Determines if a building can be placed at the given position. */
bool canPlaceBuilding(BuildingType buildingType, const MapNode& pos, const PathfindingMap& map);

}  // namespace BuildingUtils
}  // namespace Rival
