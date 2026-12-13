#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <vector>

#include "game/MapUtils.h"

using namespace Rival;

namespace TestMapUtils {

TEST_CASE("getDir should return the correct direction from an even-column node", "[map-utils]")
{
    // We are in the top part of the zigzag;
    // => Moving to the row above is diagonally north.
    // => Moving to the *same* row is diagonally south.
    const MapNode startNode = { 10, 10 };

    SECTION("destination is directly North")
    {
        REQUIRE(MapUtils::getDir(startNode, { startNode.x, startNode.y - 1 }) == Facing::North);
    }

    SECTION("destination is directly South")
    {
        REQUIRE(MapUtils::getDir(startNode, { startNode.x, startNode.y + 1 }) == Facing::South);
    }

    SECTION("destination is directly East")
    {
        REQUIRE(MapUtils::getDir(startNode, { startNode.x + 2, startNode.y }) == Facing::East);
    }

    SECTION("destination is directly West")
    {
        REQUIRE(MapUtils::getDir(startNode, { startNode.x - 2, startNode.y }) == Facing::West);
    }

    SECTION("destination is directly North-East")
    {
        REQUIRE(MapUtils::getDir(startNode, { startNode.x + 1, startNode.y - 1 }) == Facing::NorthEast);
    }

    SECTION("destination is directly North-West")
    {
        REQUIRE(MapUtils::getDir(startNode, { startNode.x - 1, startNode.y - 1 }) == Facing::NorthWest);
    }

    SECTION("destination is directly South-East")
    {
        REQUIRE(MapUtils::getDir(startNode, { startNode.x + 1, startNode.y }) == Facing::SouthEast);
    }

    SECTION("destination is directly South-West")
    {
        REQUIRE(MapUtils::getDir(startNode, { startNode.x - 1, startNode.y }) == Facing::SouthWest);
    }
}

TEST_CASE("getDir should return the correct direction from an odd-column node", "[map-utils]")
{
    // We are in the bottom part of the zigzag;
    // => Moving to the *same* row is diagonally north.
    // => Moving to the row below is diagonally south.
    const MapNode startNode = { 11, 10 };

    SECTION("destination is directly North")
    {
        REQUIRE(MapUtils::getDir(startNode, { startNode.x, startNode.y - 1 }) == Facing::North);
    }

    SECTION("destination is directly South")
    {
        REQUIRE(MapUtils::getDir(startNode, { startNode.x, startNode.y + 1 }) == Facing::South);
    }

    SECTION("destination is directly East")
    {
        REQUIRE(MapUtils::getDir(startNode, { startNode.x + 2, startNode.y }) == Facing::East);
    }

    SECTION("destination is directly West")
    {
        REQUIRE(MapUtils::getDir(startNode, { startNode.x - 2, startNode.y }) == Facing::West);
    }

    SECTION("destination is directly North-East")
    {
        REQUIRE(MapUtils::getDir(startNode, { startNode.x + 1, startNode.y }) == Facing::NorthEast);
    }

    SECTION("destination is directly North-West")
    {
        REQUIRE(MapUtils::getDir(startNode, { startNode.x - 1, startNode.y }) == Facing::NorthWest);
    }

    SECTION("destination is directly South-East")
    {
        REQUIRE(MapUtils::getDir(startNode, { startNode.x + 1, startNode.y + 1 }) == Facing::SouthEast);
    }

    SECTION("destination is directly South-West")
    {
        REQUIRE(MapUtils::getDir(startNode, { startNode.x - 1, startNode.y + 1 }) == Facing::SouthWest);
    }
}

TEST_CASE("getDir should return the direction that points most directly towards a distant tile", "[map-utils]")
{
    SECTION("mostly horizontal, from either an upper or a lower tile")
    {
        // All of these are 3 columns and 1 half-row away
        REQUIRE(MapUtils::getDir({ 2, 5 }, { 5, 4 }) == Facing::East);
        REQUIRE(MapUtils::getDir({ 2, 5 }, { 5, 5 }) == Facing::East);
        REQUIRE(MapUtils::getDir({ 3, 5 }, { 6, 5 }) == Facing::East);
        REQUIRE(MapUtils::getDir({ 3, 5 }, { 6, 6 }) == Facing::East);
    }

    SECTION("mostly vertical")
    {
        // 1 column and 9 half-rows away
        REQUIRE(MapUtils::getDir({ 10, 10 }, { 11, 5 }) == Facing::North);
    }

    SECTION("exactly diagonal")
    {
        REQUIRE(MapUtils::getDir({ 10, 10 }, { 12, 9 }) == Facing::NorthEast);
    }

    SECTION("the same offset gives the same direction, regardless of the starting tile")
    {
        const MapNode upperStart(20, 20);
        const MapNode lowerStart(21, 20);

        for (int dx = -8; dx <= 8; ++dx)
        {
            for (int dy = -8; dy <= 8; ++dy)
            {
                if ((dx + dy) % 2 != 0)
                {
                    // Not a valid offset between 2 tiles
                    continue;
                }

                const MapNode targetFromUpper =
                        MapUtils::fromHalfRow(upperStart.x + dx, MapUtils::getHalfRow(upperStart) + dy);
                const MapNode targetFromLower =
                        MapUtils::fromHalfRow(lowerStart.x + dx, MapUtils::getHalfRow(lowerStart) + dy);
                REQUIRE(MapUtils::getDir(upperStart, targetFromUpper) == MapUtils::getDir(lowerStart, targetFromLower));
            }
        }
    }
}

TEST_CASE("getLogicalDistance should return the correct distance between 2 tiles", "[map-utils]")
{
    // A Unit placed at this tile in the Scenario Editor with Sight 2...
    const MapNode origin = { 17, 14 };

    // ... should be able to see all of these tiles at the edge of its vision
    const MapNode node1 = { 17, 13 };
    const MapNode node2 = { 19, 13 };
    const MapNode node3 = { 19, 14 };

    SECTION("tiles visible with Sight 2")
    {
        REQUIRE(MapUtils::getLogicalDistance(origin, node1) == 2);
        REQUIRE(MapUtils::getLogicalDistance(origin, node2) == 2);
        REQUIRE(MapUtils::getLogicalDistance(origin, node3) == 2);
    }

    SECTION("north/south and east/west movements count as double distance")
    {
        REQUIRE(MapUtils::getLogicalDistance({ 4, 4 }, { 4, 1 }) == 6);
        REQUIRE(MapUtils::getLogicalDistance({ 4, 4 }, { 8, 4 }) == 4);
    }

    SECTION("diagonal movements count as single distance")
    {
        // Lower tile to upper tile in the row below
        REQUIRE(MapUtils::getLogicalDistance({ 1, 1 }, { 2, 2 }) == 1);

        // Upper tile to upper tile in the row below (2 diagonal movements)
        REQUIRE(MapUtils::getLogicalDistance({ 2, 1 }, { 4, 2 }) == 2);
    }
}

TEST_CASE("getTileOffset should return the distance in columns and half-rows", "[map-utils]")
{
    SECTION("the same tile")
    {
        const MapUtils::TileOffset offset = MapUtils::getTileOffset({ 3, 3 }, { 3, 3 });
        REQUIRE(offset.columns == 0);
        REQUIRE(offset.halfRows == 0);
    }

    SECTION("north/south movement spans 2 half-rows")
    {
        const MapUtils::TileOffset offset = MapUtils::getTileOffset({ 3, 3 }, { 3, 2 });
        REQUIRE(offset.columns == 0);
        REQUIRE(offset.halfRows == 2);
    }

    SECTION("east/west movement spans 2 columns")
    {
        const MapUtils::TileOffset offset = MapUtils::getTileOffset({ 3, 3 }, { 5, 3 });
        REQUIRE(offset.columns == 2);
        REQUIRE(offset.halfRows == 0);
    }

    SECTION("diagonal movement spans 1 column and 1 half-row, from either an upper or a lower tile")
    {
        struct Bounds : MapBounds
        {
            int getWidth() const override
            {
                return 10;
            }
            int getHeight() const override
            {
                return 10;
            }
        };

        for (const MapNode from : { MapNode(2, 3), MapNode(3, 3) })
        {
            for (Facing dir : { Facing::NorthEast, Facing::NorthWest, Facing::SouthEast, Facing::SouthWest })
            {
                const MapNode to = *MapUtils::getNeighbor(from, dir, Bounds());
                const MapUtils::TileOffset offset = MapUtils::getTileOffset(from, to);
                REQUIRE(offset.columns == 1);
                REQUIRE(offset.halfRows == 1);
            }
        }
    }
}

TEST_CASE("getHalfRow and fromHalfRow should convert between rows and half-rows", "[map-utils]")
{
    SECTION("lower tiles are half a row below upper tiles")
    {
        REQUIRE(MapUtils::getHalfRow({ 2, 3 }) == 6);
        REQUIRE(MapUtils::getHalfRow({ 3, 3 }) == 7);
    }

    SECTION("converting to half-rows and back gives the original tile, even outside the map")
    {
        for (int x = -5; x <= 5; ++x)
        {
            for (int y = -3; y <= 3; ++y)
            {
                const MapNode node(x, y);
                REQUIRE(MapUtils::fromHalfRow(x, MapUtils::getHalfRow(node)) == node);
            }
        }
    }
}

TEST_CASE("moveInDirection should move in a straight line", "[map-utils]")
{
    SECTION("north/south and east/west")
    {
        REQUIRE(MapUtils::moveInDirection({ 2, 3 }, Facing::North, 2) == MapNode(2, 1));
        REQUIRE(MapUtils::moveInDirection({ 2, 3 }, Facing::East, 2) == MapNode(6, 3));
    }

    SECTION("diagonally, from either an upper or a lower tile")
    {
        REQUIRE(MapUtils::moveInDirection({ 2, 3 }, Facing::NorthEast, 3) == MapNode(5, 1));
        REQUIRE(MapUtils::moveInDirection({ 3, 3 }, Facing::NorthEast, 3) == MapNode(6, 2));
    }

    SECTION("outside the map")
    {
        REQUIRE(MapUtils::moveInDirection({ 0, 0 }, Facing::NorthWest, 2) == MapNode(-2, -1));
    }
}

TEST_CASE("getTileDistance should return the correct distance between 2 tiles", "[map-utils]")
{
    // These points were plotted using the Scenario Editor to calculate the expected distance
    const MapNode node1 = { 10, 10 };
    const MapNode node2 = { 11, 10 };
    const MapNode node3 = { 12, 15 };
    const MapNode node4 = { 13, 15 };
    const MapNode node5 = { 21, 15 };
    const MapNode node6 = { 24, 15 };

    SECTION("tiles are east-west neighbours")
    {
        REQUIRE(MapUtils::getTileDistance(node1, { node1.x + MapUtils::eastWestTileSpan, node1.y }) == 1);
    }

    SECTION("tiles are north-south neighbours")
    {
        REQUIRE(MapUtils::getTileDistance(node1, { node1.x, node1.y - 1 }) == 1);
    }

    SECTION("tiles are diagonal neighbours (same row)")
    {
        REQUIRE(MapUtils::getTileDistance(node1, { node1.x + 1, node1.y }) == 1);
    }

    SECTION("tiles are diagonal neighbours (different rows)")
    {
        REQUIRE(MapUtils::getTileDistance(node1, { node1.x + 1, node1.y - 1 }) == 1);
    }

    SECTION("tiles are in a direct diagonal line (upper -> lower)")
    {
        REQUIRE(MapUtils::getTileDistance(node1, node5) == 11);
    }

    SECTION("tiles are in a direct diagonal line (lower -> lower)")
    {
        REQUIRE(MapUtils::getTileDistance(node2, node5) == 10);
    }

    SECTION("tiles are somewhat diagonal, with some extra vertical distance (lower -> upper)")
    {
        REQUIRE(MapUtils::getTileDistance(node2, node3) == 5);
    }

    SECTION("tiles are somewhat diagonal, with some extra vertical distance (lower -> lower)")
    {
        REQUIRE(MapUtils::getTileDistance(node2, node4) == 6);
    }

    SECTION("tiles are somewhat diagonal, with some extra vertical distance (upper -> lower)")
    {
        REQUIRE(MapUtils::getTileDistance(node1, { node1.x + 1, node1.y + 1 }) == 2);
    }

    SECTION("tiles are somewhat diagonal, with some extra horizontal distance (lower -> upper)")
    {
        REQUIRE(MapUtils::getTileDistance(node2, node6) == 11);
    }

    SECTION("tiles are in a direct horizontal line")
    {
        REQUIRE(MapUtils::getTileDistance(node4, node5) == 4);
    }

    SECTION("tiles are in the same row but not directly horizontal (upper -> lower)")
    {
        REQUIRE(MapUtils::getTileDistance(node3, node5) == 5);
    }
}

TEST_CASE("isInAutoTargetRange should match the original game", "[map-utils]")
{
    // Results measured in the original game, using a Knight at this (lower) tile
    const MapNode origin = { 13, 9 };

    SECTION("range 3")
    {
        REQUIRE(MapUtils::isInAutoTargetRange(origin, { 14, 12 }, 3));
        REQUIRE(MapUtils::isInAutoTargetRange(origin, { 17, 9 }, 3));
        REQUIRE(MapUtils::isInAutoTargetRange(origin, { 16, 11 }, 3));
        REQUIRE_FALSE(MapUtils::isInAutoTargetRange(origin, { 13, 12 }, 3));
        REQUIRE_FALSE(MapUtils::isInAutoTargetRange(origin, { 19, 9 }, 3));
        REQUIRE_FALSE(MapUtils::isInAutoTargetRange(origin, { 17, 11 }, 3));
    }

    SECTION("range 5")
    {
        REQUIRE(MapUtils::isInAutoTargetRange(origin, { 13, 13 }, 5));
        REQUIRE_FALSE(MapUtils::isInAutoTargetRange(origin, { 15, 13 }, 5));
    }

    SECTION("range 10")
    {
        REQUIRE(MapUtils::isInAutoTargetRange(origin, { 28, 10 }, 10));
        REQUIRE(MapUtils::isInAutoTargetRange(origin, { 25, 13 }, 10));
        REQUIRE(MapUtils::isInAutoTargetRange(origin, { 17, 16 }, 10));
        REQUIRE_FALSE(MapUtils::isInAutoTargetRange(origin, { 28, 11 }, 10));
        REQUIRE_FALSE(MapUtils::isInAutoTargetRange(origin, { 24, 15 }, 10));
        REQUIRE_FALSE(MapUtils::isInAutoTargetRange(origin, { 13, 17 }, 10));
    }

    SECTION("the search radius encloses every tile in range")
    {
        for (int range = 1; range <= 10; ++range)
        {
            const int radius = MapUtils::getAutoTargetSearchRadius(range);
            for (int x = 0; x < 50; ++x)
            {
                for (int y = 0; y < 50; ++y)
                {
                    const MapNode node = { x, y };
                    if (MapUtils::isInAutoTargetRange(origin, node, range))
                    {
                        REQUIRE(MapUtils::getLogicalDistance(origin, node) <= radius);
                    }
                }
            }
        }
    }
}

class TestBounds : public MapBounds
{
public:
    TestBounds(int width, int height)
        : width(width)
        , height(height)
    {
    }

    int getWidth() const override
    {
        return width;
    }

    int getHeight() const override
    {
        return height;
    }

private:
    int width;
    int height;
};

std::vector<MapNode> getTilesInSight(const MapNode& centre, int sight, const MapBounds& area)
{
    std::vector<MapNode> tiles;
    MapUtils::forEachTileInSight(centre, sight, area, [&](const MapNode& node) { tiles.push_back(node); });
    return tiles;
}

bool contains(const std::vector<MapNode>& tiles, const MapNode& node)
{
    return std::find(tiles.cbegin(), tiles.cend(), node) != tiles.cend();
}

/** Offset of a tile from a centre tile, in columns and half-rows. */
struct Offset
{
    int columns;
    int halfRows;
};

TEST_CASE("forEachTileInSight should visit the same tiles as the original game", "[map-utils]")
{
    // Tiles in sight in the original game, measured from screenshots.
    // Only one quadrant is listed; the sight area is symmetrical.
    const std::vector<std::vector<Offset>> expectedQuadrants = {
        // Sight 2
        { { 0, 0 }, { 1, 1 } },
        // Sight 3
        { { 0, 0 }, { 0, 2 }, { 1, 1 }, { 1, 3 }, { 2, 0 }, { 2, 2 }, { 3, 1 } },
        // Sight 4
        { { 0, 0 }, { 0, 2 }, { 0, 4 }, { 1, 1 }, { 1, 3 }, { 2, 0 }, { 2, 2 }, { 2, 4 }, { 3, 1 }, { 3, 3 }, { 4, 0 },
                { 4, 2 } },
        // Sight 5
        { { 0, 0 }, { 0, 2 }, { 0, 4 }, { 0, 6 }, { 1, 1 }, { 1, 3 }, { 1, 5 }, { 2, 0 }, { 2, 2 }, { 2, 4 }, { 3, 1 },
                { 3, 3 }, { 3, 5 }, { 4, 0 }, { 4, 2 }, { 4, 4 }, { 5, 1 }, { 5, 3 }, { 6, 0 } },
    };

    const TestBounds area(30, 30);

    for (const MapNode centre : { MapNode { 14, 14 }, MapNode { 15, 14 } })
    {
        for (int sight = 2; sight <= 5; ++sight)
        {
            const std::vector<Offset>& expectedQuadrant = expectedQuadrants[sight - 2];
            const std::vector<MapNode> tiles = getTilesInSight(centre, sight, area);

            std::vector<MapNode> expectedTiles;
            for (const Offset& offset : expectedQuadrant)
            {
                for (const int columnSign : { 1, -1 })
                {
                    for (const int halfRowSign : { 1, -1 })
                    {
                        const MapNode node = MapUtils::fromHalfRow(centre.x + columnSign * offset.columns,
                                MapUtils::getHalfRow(centre) + halfRowSign * offset.halfRows);
                        if (!contains(expectedTiles, node))
                        {
                            expectedTiles.push_back(node);
                        }
                    }
                }
            }

            REQUIRE(tiles.size() == expectedTiles.size());
            for (const MapNode& node : expectedTiles)
            {
                REQUIRE(contains(tiles, node));
            }
        }
    }
}

TEST_CASE("forEachTileInSight should skip tiles outside the map", "[map-utils]")
{
    const TestBounds area(5, 5);

    SECTION("near the top-left corner")
    {
        const std::vector<MapNode> tiles = getTilesInSight({ 0, 0 }, 3, area);
        REQUIRE(tiles.size() == 7);
        REQUIRE(contains(tiles, { 0, 0 }));
        REQUIRE(contains(tiles, { 0, 1 }));
        REQUIRE(contains(tiles, { 1, 0 }));
        REQUIRE(contains(tiles, { 1, 1 }));
        REQUIRE(contains(tiles, { 2, 0 }));
        REQUIRE(contains(tiles, { 2, 1 }));
        REQUIRE(contains(tiles, { 3, 0 }));
    }

    SECTION("sight covering the whole map")
    {
        const std::vector<MapNode> tiles = getTilesInSight({ 2, 2 }, 20, area);
        REQUIRE(tiles.size() == 25);
    }
}

}  // namespace TestMapUtils
