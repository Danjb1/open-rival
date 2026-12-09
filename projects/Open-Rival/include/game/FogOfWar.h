#pragma once

#include <cstdint>
#include <vector>

#include "game/MapUtils.h"

namespace Rival {

/**
 * Tracks which tiles a single player has explored, and which tiles they can currently see.
 *
 * Explored tiles stay explored forever. A tile is visible while at least one source of sight covers it.
 */
class FogOfWar : public MapBounds
{
public:
    FogOfWar(int width, int height);
    virtual ~FogOfWar() = default;

    // Begin MapBounds override
    int getWidth() const override
    {
        return width;
    }

    int getHeight() const override
    {
        return height;
    }
    // End MapBounds override

    bool isExplored(const MapNode& pos) const;
    bool isVisible(const MapNode& pos) const;

    /** Explores all tiles in sight of the given tile (see `MapUtils::isInSight`), and adds 1 to their sight counts. */
    void addSight(const MapNode& centre, int sight);

    /** Subtracts 1 from the sight counts of all tiles in sight of the given tile.
     * Must match a previous call to `addSight`. */
    void removeSight(const MapNode& centre, int sight);

private:
    int toIndex(const MapNode& pos) const
    {
        return pos.y * width + pos.x;
    }

private:
    int width;
    int height;

    std::vector<bool> explored;

    /** Number of sources of sight that currently cover each tile. */
    std::vector<std::uint16_t> sightCounts;
};

}  // namespace Rival
