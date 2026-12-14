#include <catch2/catch_test_macros.hpp>

#include <memory>
#include <vector>

#include "entity/Tree.h"
#include "game/ResourceMap.h"
#include "game/Tile.h"
#include "game/World.h"

using namespace Rival;

namespace TestResourceMap {

SCENARIO("ResourceMap finds the nearest available resource", "[resources]")
{
    GIVEN("A ResourceMap containing resources of different types")
    {
        ResourceMap resourceMap;
        resourceMap.addResource(ResourceType::Gold, { 10, 10 });
        resourceMap.addResource(ResourceType::Gold, { 2, 2 });
        resourceMap.addResource(ResourceType::Wood, { 1, 1 });

        WHEN("the nearest gold is requested")
        {
            const Resource* resource = resourceMap.getNearestAvailableResource(ResourceType::Gold, { 1, 1 });

            THEN("the nearest gold resource is returned, ignoring other types")
            {
                REQUIRE(resource);
                REQUIRE(resource->pos == MapNode { 2, 2 });
            }
        }

        WHEN("the nearest gold is allocated to a gatherer")
        {
            REQUIRE(resourceMap.allocateResource({ 2, 2 }, 7));

            THEN("it is no longer available")
            {
                const Resource* resource = resourceMap.getNearestAvailableResource(ResourceType::Gold, { 1, 1 });
                REQUIRE(resource);
                REQUIRE(resource->pos == MapNode { 10, 10 });
            }

            THEN("it cannot be allocated to a different gatherer")
            {
                REQUIRE_FALSE(resourceMap.allocateResource({ 2, 2 }, 8));
            }

            AND_WHEN("it is released by a different gatherer")
            {
                resourceMap.releaseResource({ 2, 2 }, 8);

                THEN("it remains allocated")
                {
                    REQUIRE_FALSE(resourceMap.getResource({ 2, 2 })->isAvailable());
                }
            }

            AND_WHEN("it is released by its gatherer")
            {
                resourceMap.releaseResource({ 2, 2 }, 7);

                THEN("it becomes available again")
                {
                    REQUIRE(resourceMap.getResource({ 2, 2 })->isAvailable());
                }
            }
        }

        WHEN("all gold is allocated")
        {
            resourceMap.allocateResource({ 2, 2 }, 7);
            resourceMap.allocateResource({ 10, 10 }, 8);

            THEN("no gold is available")
            {
                REQUIRE_FALSE(resourceMap.getNearestAvailableResource(ResourceType::Gold, { 1, 1 }));
            }
        }

        WHEN("a resource is removed")
        {
            resourceMap.removeResource({ 1, 1 });

            THEN("it can no longer be found")
            {
                REQUIRE_FALSE(resourceMap.getResource({ 1, 1 }));
                REQUIRE_FALSE(resourceMap.getNearestAvailableResource(ResourceType::Wood, { 1, 1 }));
            }
        }
    }
}

SCENARIO("ResourceMap breaks distance ties by position", "[resources]")
{
    GIVEN("2 resources equidistant from a tile, added in either order")
    {
        ResourceMap resourceMapA;
        resourceMapA.addResource(ResourceType::Wood, { 4, 2 });
        resourceMapA.addResource(ResourceType::Wood, { 4, 6 });

        ResourceMap resourceMapB;
        resourceMapB.addResource(ResourceType::Wood, { 4, 6 });
        resourceMapB.addResource(ResourceType::Wood, { 4, 2 });

        THEN("the same resource is chosen")
        {
            const MapNode from = { 4, 4 };
            REQUIRE(resourceMapA.getNearestAvailableResource(ResourceType::Wood, from)->pos == MapNode { 4, 2 });
            REQUIRE(resourceMapB.getNearestAvailableResource(ResourceType::Wood, from)->pos == MapNode { 4, 2 });
        }
    }
}

SCENARIO("The World tracks resource tiles", "[resources][world]")
{
    GIVEN("A World containing gold and cropland tiles")
    {
        std::vector<Tile> tiles(5 * 5, Tile(TileType::Grass, 0));
        tiles[1 * 5 + 2] = Tile(TileType::Gold, 0);
        tiles[3 * 5 + 1] = Tile(TileType::Cropland, 0);
        World world(5, 5, false, tiles);

        THEN("each resource tile has a resource")
        {
            const ResourceMap& resourceMap = world.getResourceMap();
            REQUIRE(resourceMap.getResources(ResourceType::Gold).size() == 1);
            REQUIRE(resourceMap.getResource({ 2, 1 })->type == ResourceType::Gold);
            REQUIRE(resourceMap.getResource({ 2, 1 })->quantity == Resource::fullGoldQuantity);
            REQUIRE(resourceMap.getResources(ResourceType::Food).size() == 1);
            REQUIRE(resourceMap.getResource({ 1, 3 })->type == ResourceType::Food);
            REQUIRE(resourceMap.getResources(ResourceType::Wood).empty());
        }
    }
}

SCENARIO("The World tracks trees as wood resources", "[resources][world]")
{
    GIVEN("An empty World")
    {
        World world(5, 5, false);

        WHEN("a tree is added")
        {
            auto tree = std::make_shared<Tree>();
            world.addEntity(tree, 2, 2);

            THEN("a wood resource is added for the tree")
            {
                const Resource* resource = world.getResourceMap().getResource({ 2, 2 });
                REQUIRE(resource);
                REQUIRE(resource->type == ResourceType::Wood);
                REQUIRE(resource->entityId == tree->getId());
            }

            AND_WHEN("the tree is removed")
            {
                world.removeEntity(tree);
                tree->removedFromWorld();

                THEN("its resource is removed")
                {
                    REQUIRE_FALSE(world.getResourceMap().getResource({ 2, 2 }));
                }
            }
        }
    }
}

}  // namespace TestResourceMap
