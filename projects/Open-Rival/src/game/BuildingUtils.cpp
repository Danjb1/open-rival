#include "game/BuildingUtils.h"

#include "entity/Building.h"
#include "game/PassabilityMap.h"

namespace Rival { namespace BuildingUtils {

BuildingFootprint getFootprint(BuildingType buildingType, const MapNode& pos)
{
    if (Building::isWall(buildingType))
    {
        return { pos, pos, pos, pos };
    }

    // Big entities are positioned at their southernmost tile (see PassabilityComponent)
    return {
        MapUtils::moveInDirection(pos, Facing::North, 1),
        MapUtils::moveInDirection(pos, Facing::NorthEast, 1),
        pos,
        MapUtils::moveInDirection(pos, Facing::NorthWest, 1),
    };
}

bool isTileClear(const MapNode& tile, const PathfindingMap& map)
{
    if (!tile.isValid() || tile.x >= map.getWidth() || tile.y >= map.getHeight())
    {
        return false;
    }

    // Flying units do not obstruct buildings
    constexpr TilePassability ignoredFlags =  //
            TilePassability::FlyingUnit       //
            | TilePassability::FlyingUnitPendingMove | TilePassability::FlyingUnitLeaving;
    return (map.getPassability(tile) & ~ignoredFlags) == TilePassability::Clear;
}

bool canPlaceBuilding(BuildingType buildingType, const MapNode& pos, const PathfindingMap& map)
{
    const BuildingFootprint footprint = getFootprint(buildingType, pos);
    return isTileClear(footprint.north, map)      //
            && isTileClear(footprint.east, map)   //
            && isTileClear(footprint.south, map)  //
            && isTileClear(footprint.west, map);
}

}}  // namespace Rival::BuildingUtils
