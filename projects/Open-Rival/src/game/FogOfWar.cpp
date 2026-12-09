#include "game/FogOfWar.h"

#include "utils/LogUtils.h"

namespace Rival {

FogOfWar::FogOfWar(int width, int height)
    : width(width)
    , height(height)
    , explored(width * height, false)
    , sightCounts(width * height, 0)
{
}

bool FogOfWar::isExplored(const MapNode& pos) const
{
    return explored[toIndex(pos)];
}

bool FogOfWar::isVisible(const MapNode& pos) const
{
    return sightCounts[toIndex(pos)] > 0;
}

void FogOfWar::addSight(const MapNode& centre, int radius)
{
    MapUtils::forEachTileInRadius(centre, radius, *this, [&](const MapNode& node) {
        const int index = toIndex(node);
        explored[index] = true;
        ++sightCounts[index];
    });
}

void FogOfWar::removeSight(const MapNode& centre, int radius)
{
    MapUtils::forEachTileInRadius(centre, radius, *this, [&](const MapNode& node) {
        std::uint16_t& sightCount = sightCounts[toIndex(node)];
        if (sightCount == 0)
        {
            LOG_WARN("Tried to remove sight from a tile that is not visible: ({}, {})", node.x, node.y);
            return;
        }
        --sightCount;
    });
}

}  // namespace Rival
