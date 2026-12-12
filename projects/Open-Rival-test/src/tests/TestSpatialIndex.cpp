#include <catch2/catch_test_macros.hpp>

#include <algorithm>  // std::any_of, std::count

#include "game/SpatialIndex.h"

using namespace Rival;

namespace TestSpatialIndex {

SCENARIO("SpatialIndex can be used to retrieve entities", "[spatialIndex]")
{
    GIVEN("A SpatialIndex containing a handful of Entities")
    {
        SpatialIndex spatialIndex(64, 64);

        std::vector<SpatialEntity> entities = {
            // 2 entities in the same tile
            { 0, { 0, 0 } },
            { 1, { 0, 0 } },

            // 2 entities within radius 1 of {8, 8}, but across chunk boundaries
            { 2, { 7, 7 } },
            { 3, { 9, 8 } },

            // Some other entity, far away
            { 4, { 32, 32 } },
        };

        for (auto& e : entities)
        {
            spatialIndex.addEntity(e);
        }

        WHEN("retrieving Entities in a specific tile")
        {
            std::vector<int> entityIds = spatialIndex.getEntitiesAt({ 0, 0 });

            THEN("only those Entities are returned")
            {
                REQUIRE(entityIds.size() == 2);
                REQUIRE(std::any_of(entityIds.cbegin(), entityIds.cend(), [](auto id) { return id == 0; }));
                REQUIRE(std::any_of(entityIds.cbegin(), entityIds.cend(), [](auto id) { return id == 1; }));
            }
        }

        WHEN("retrieving Entities in a certain radius of a tile")
        {
            std::vector<int> entityIds = spatialIndex.getEntitiesInRadius({ 8, 8 }, 1);

            THEN("only Entities within the radius are returned")
            {
                REQUIRE(entityIds.size() == 2);
                REQUIRE(std::any_of(entityIds.cbegin(), entityIds.cend(), [](auto id) { return id == 2; }));
                REQUIRE(std::any_of(entityIds.cbegin(), entityIds.cend(), [](auto id) { return id == 3; }));
            }
        }
    }
}

SCENARIO("Entities are retrieved in ascending order of ID", "[spatialIndex]")
{
    GIVEN("A SpatialIndex containing Entities that were not added in ID order")
    {
        SpatialIndex spatialIndex(64, 64);

        // Same tile
        spatialIndex.addEntity({ 5, { 7, 7 } });
        spatialIndex.addEntity({ 1, { 7, 7 } });
        spatialIndex.addEntity({ 3, { 7, 7 } });

        // Neighboring chunk
        spatialIndex.addEntity({ 4, { 9, 8 } });
        spatialIndex.addEntity({ 2, { 9, 8 } });

        // Big Entity that also covers {7, 7}
        spatialIndex.addEntity({ 0, { 8, 8 }, /* isBig = */ true });

        WHEN("retrieving Entities in a specific tile")
        {
            THEN("they are ordered by ID")
            {
                REQUIRE(spatialIndex.getEntitiesAt({ 7, 7 }) == std::vector<int> { 0, 1, 3, 5 });
            }
        }

        WHEN("retrieving Entities in a radius that spans multiple chunks")
        {
            THEN("they are ordered by ID")
            {
                REQUIRE(spatialIndex.getEntitiesInRadius({ 8, 8 }, 1) == std::vector<int> { 0, 1, 2, 3, 4, 5 });
            }
        }
    }
}

SCENARIO("Entities can be removed from a SpatialIndex", "[spatialIndex]")
{
    GIVEN("A SpatialIndex containing an Entity")
    {
        SpatialIndex spatialIndex(64, 64);

        int entityId = 0;
        MapNode pos { 5, 5 };
        spatialIndex.addEntity({ entityId, pos });

        REQUIRE(spatialIndex.getEntitiesAt(pos).size() == 1);

        WHEN("the Entity is removed")
        {
            spatialIndex.removeEntity(entityId);

            THEN("the Entity can no longer be retrieved")
            {
                REQUIRE(spatialIndex.getEntitiesAt(pos).size() == 0);
            }
        }
    }
}

SCENARIO("Entities can be moved within a SpatialIndex", "[spatialIndex]")
{
    GIVEN("A SpatialIndex containing an Entity")
    {
        SpatialIndex spatialIndex(64, 64);

        int entityId = 0;
        MapNode startPos { 5, 5 };
        spatialIndex.addEntity({ entityId, startPos });

        WHEN("the Entity is moved")
        {
            MapNode newPos { 10, 10 };
            spatialIndex.moveEntity(0, newPos);

            THEN("the Entity can no longer be retrieved at the previous location")
            {
                REQUIRE(spatialIndex.getEntitiesAt(startPos).size() == 0);
            }

            THEN("the Entity can be retrieved using the new location")
            {
                REQUIRE(spatialIndex.getEntitiesAt(newPos).size() == 1);
            }
        }
    }
}

SCENARIO("Big Entities can be retrieved from any tile they cover", "[spatialIndex]")
{
    // Checks that the Entity is found exactly once at each covered tile, and at no other tile on the map
    const auto requireCoversOnly = [](const SpatialIndex& spatialIndex, const std::vector<MapNode>& coveredTiles) {
        for (int y = 0; y < 64; ++y)
        {
            for (int x = 0; x < 64; ++x)
            {
                const MapNode tile { x, y };
                const std::size_t expectedCount = std::count(coveredTiles.cbegin(), coveredTiles.cend(), tile);
                CAPTURE(tile);
                REQUIRE(spatialIndex.getEntitiesAt(tile).size() == expectedCount);
            }
        }
    };

    GIVEN("A SpatialIndex")
    {
        SpatialIndex spatialIndex(64, 64);

        WHEN("a big Entity is added at an upper tile, in the corner of a chunk")
        {
            spatialIndex.addEntity({ 0, { 8, 8 }, /* isBig = */ true });

            THEN("it is found at every tile it covers, including those in neighboring chunks")
            {
                requireCoversOnly(spatialIndex, { { 8, 8 }, { 7, 7 }, { 8, 7 }, { 9, 7 } });
            }
        }

        WHEN("a big Entity is added at a lower tile, in the corner of a chunk")
        {
            spatialIndex.addEntity({ 0, { 15, 8 }, /* isBig = */ true });

            THEN("it is found at every tile it covers, including those in neighboring chunks")
            {
                requireCoversOnly(spatialIndex, { { 15, 8 }, { 14, 8 }, { 15, 7 }, { 16, 8 } });
            }

            AND_WHEN("it is moved")
            {
                spatialIndex.moveEntity(0, { 20, 20 });

                THEN("it is only found at the tiles it now covers")
                {
                    requireCoversOnly(spatialIndex, { { 20, 20 }, { 19, 19 }, { 20, 19 }, { 21, 19 } });
                }
            }

            AND_WHEN("it is removed")
            {
                spatialIndex.removeEntity(0);

                THEN("it is no longer found at any tile")
                {
                    requireCoversOnly(spatialIndex, {});
                }
            }
        }

        WHEN("a small Entity is added")
        {
            spatialIndex.addEntity({ 0, { 8, 8 } });

            THEN("it is only found at its own tile")
            {
                requireCoversOnly(spatialIndex, { { 8, 8 } });
            }
        }
    }
}

SCENARIO("SpatialIndex works for maps that are not 64 tiles wide", "[spatialIndex]")
{
    GIVEN("A small SpatialIndex with an Entity in the far corner")
    {
        // 20x20 tiles = 3x3 chunks (with partial chunks at the edges)
        SpatialIndex spatialIndex(20, 20);
        MapNode pos { 19, 19 };
        spatialIndex.addEntity({ 0, pos });

        WHEN("retrieving Entities in that tile")
        {
            std::vector<int> entityIds = spatialIndex.getEntitiesAt(pos);

            THEN("the Entity is returned")
            {
                REQUIRE(entityIds.size() == 1);
            }
        }

        WHEN("retrieving Entities in a radius around that tile")
        {
            std::vector<int> entityIds = spatialIndex.getEntitiesInRadius(pos, 1);

            THEN("the Entity is returned")
            {
                REQUIRE(entityIds.size() == 1);
            }
        }
    }

    GIVEN("A wide SpatialIndex with an Entity beyond the 8th chunk column")
    {
        // 128x64 tiles = 16x8 chunks
        SpatialIndex spatialIndex(128, 64);
        spatialIndex.addEntity({ 0, { 64, 0 } });

        WHEN("retrieving Entities in a radius that covers the whole map")
        {
            std::vector<int> entityIds = spatialIndex.getEntitiesInRadius({ 64, 32 }, 200);

            THEN("the Entity is returned exactly once")
            {
                REQUIRE(entityIds.size() == 1);
            }
        }

        WHEN("retrieving Entities from a tile in a different chunk")
        {
            // Chunk (0, 1) previously shared storage with chunk (8, 0)
            std::vector<int> entityIds = spatialIndex.getEntitiesInRadius({ 0, 8 }, 1);

            THEN("the Entity is not returned")
            {
                REQUIRE(entityIds.empty());
            }
        }
    }
}

SCENARIO("SpatialIndex handles positions near or beyond the edge of the map", "[spatialIndex]")
{
    GIVEN("A SpatialIndex with an Entity at the origin")
    {
        SpatialIndex spatialIndex(20, 20);
        spatialIndex.addEntity({ 0, { 0, 0 } });

        WHEN("retrieving Entities in a radius that extends beyond the edge of the map")
        {
            std::vector<int> entityIds = spatialIndex.getEntitiesInRadius({ 1, 1 }, 10);

            THEN("the Entity is returned")
            {
                REQUIRE(entityIds.size() == 1);
            }
        }

        WHEN("adding an Entity outside the map")
        {
            spatialIndex.addEntity({ 1, { -1, 0 } });

            THEN("the Entity is not indexed")
            {
                REQUIRE(spatialIndex.getEntitiesAt({ -1, 0 }).empty());
                REQUIRE(spatialIndex.getEntitiesInRadius({ 0, 0 }, 1).size() == 1);
            }
        }
    }
}

}  // namespace TestSpatialIndex
