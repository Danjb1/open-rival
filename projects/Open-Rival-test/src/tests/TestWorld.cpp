#include <catch2/catch_test_macros.hpp>

#include <memory>
#include <vector>

#include "entity/Decoration.h"
#include "entity/Unit.h"
#include "entity/components/OwnerComponent.h"
#include "game/ProximityListener.h"
#include "game/World.h"
#include "utils/EntityTestUtils.h"

using namespace Rival;

namespace TestWorld {

SCENARIO("Entities added while iterating over the World are deferred", "[world]")
{
    GIVEN("A World containing an Entity")
    {
        World world(5, 5, false);
        world.addEntity(EntityTestUtils::makeUnit(), 1, 1);

        WHEN("an Entity is added while iterating over Entities")
        {
            std::shared_ptr<Unit> newEntity = EntityTestUtils::makeUnit();
            int numEntitiesVisited = 0;

            world.forEachMutableEntity([&](const auto&) {
                ++numEntitiesVisited;
                world.addEntity(newEntity, 2, 2);
            });

            THEN("the Entity is not added immediately")
            {
                REQUIRE(numEntitiesVisited == 1);
                REQUIRE(world.getEntities().size() == 1);
            }

            AND_WHEN("pending Entities are added")
            {
                world.addPendingEntities();

                THEN("the Entity is present in the World")
                {
                    REQUIRE(world.getEntities().size() == 2);
                    REQUIRE(world.getEntitiesAt({ 2, 2 }).size() == 1);
                }
            }
        }

        WHEN("an Entity is requested to be added while iterating over Entities")
        {
            world.forEachMutableEntity([&](const auto&) { world.requestAddEntity(EntityTestUtils::makeUnit(), 2, 2); });

            THEN("the Entity is added along with the other pending Entities")
            {
                REQUIRE(world.getEntities().size() == 1);
                world.addPendingEntities();
                REQUIRE(world.getEntities().size() == 2);
            }
        }
    }
}

SCENARIO("Entities cannot be removed while iterating over the World", "[world]")
{
    GIVEN("A World containing an Entity")
    {
        World world(5, 5, false);
        std::shared_ptr<Unit> entity = EntityTestUtils::makeUnit();
        world.addEntity(entity, 1, 1);

        WHEN("the Entity is removed while iterating over Entities")
        {
            world.forEachMutableEntity([&](const auto& e) { world.removeEntity(e); });

            THEN("the Entity is still present")
            {
                REQUIRE(world.getEntities().size() == 1);
            }
        }

        WHEN("the Entity is removed after iterating over Entities")
        {
            world.forEachMutableEntity([](const auto&) {});
            world.removeEntity(entity);

            THEN("the Entity is removed")
            {
                REQUIRE(world.getEntities().empty());
            }
        }
    }
}

SCENARIO("Entities cannot be added outside the World", "[world]")
{
    GIVEN("An empty World")
    {
        World world(5, 5, false);

        WHEN("Entities are added outside the map")
        {
            world.addEntity(EntityTestUtils::makeUnit(), -1, 0);
            world.addEntity(EntityTestUtils::makeUnit(), 0, -1);
            world.addEntity(EntityTestUtils::makeUnit(), 5, 0);
            world.addEntity(EntityTestUtils::makeUnit(), 0, 5);

            THEN("they are not added")
            {
                REQUIRE(world.getEntities().empty());
            }
        }

        WHEN("an Entity is added at the edge of the map")
        {
            world.addEntity(EntityTestUtils::makeUnit(), 4, 4);

            THEN("it is added")
            {
                REQUIRE(world.getEntities().size() == 1);
            }
        }
    }
}

/** ProximityListener that records the position of each Entity at the time of the event. */
class TestProximityListener final : public ProximityListener
{
public:
    TestProximityListener(const World& world)
        : world(world)
    {
    }

    void onProximityEvent(int entityId) override
    {
        const Entity* entity = world.getEntity(entityId);
        REQUIRE(entity);
        REQUIRE(entity->getId() == entityId);
        positions.push_back(entity->getPos());
    }

    std::vector<MapNode> positions;

private:
    const World& world;
};

SCENARIO("Listeners are notified when Entities are added or moved nearby", "[world]")
{
    GIVEN("A World with a proximity listener")
    {
        World world(20, 20, false);
        auto listener = std::make_shared<TestProximityListener>(world);
        world.addProximityListener(listener, { 5, 5 }, 2);

        WHEN("an Entity is added within the radius")
        {
            world.addEntity(EntityTestUtils::makeUnit(), 5, 6);

            THEN("the listener is notified, and the Entity is already initialized")
            {
                REQUIRE(listener->positions == std::vector<MapNode> { { 5, 6 } });
            }
        }

        WHEN("an Entity is added outside the radius")
        {
            std::shared_ptr<Unit> entity = EntityTestUtils::makeUnit();
            world.addEntity(entity, 15, 15);

            THEN("the listener is not notified")
            {
                REQUIRE(listener->positions.empty());
            }

            AND_WHEN("the Entity moves into, within, and out of the radius")
            {
                entity->setPos({ 5, 6 });
                entity->setPos({ 5, 5 });
                entity->setPos({ 15, 15 });

                THEN("the listener is notified of each position within the radius")
                {
                    REQUIRE(listener->positions == std::vector<MapNode> { { 5, 6 }, { 5, 5 } });
                }
            }
        }

        WHEN("the listener is removed")
        {
            world.removeProximityListener(listener);
            world.addEntity(EntityTestUtils::makeUnit(), 5, 5);

            THEN("it is not notified")
            {
                REQUIRE(listener->positions.empty());
            }
        }
    }
}

std::shared_ptr<Unit> makeOwnedUnit(int playerId)
{
    auto unit = std::make_shared<Unit>(UnitType::Knight, "", false, 0.f);
    unit->attach(std::make_shared<OwnerComponent>(playerId));
    return unit;
}

std::shared_ptr<Unit> makeMonster()
{
    return std::make_shared<Unit>(UnitType::Devil, "", false, 0.f);
}

SCENARIO("The World can determine which Entities are enemies", "[world]")
{
    World world(5, 5, false);
    const Decoration decoration;

    WHEN("Entities belong to the same player")
    {
        THEN("they are not enemies")
        {
            REQUIRE_FALSE(world.areEnemies(*makeOwnedUnit(1), *makeOwnedUnit(1)));
        }
    }

    WHEN("Entities belong to different players")
    {
        THEN("they are enemies")
        {
            REQUIRE(world.areEnemies(*makeOwnedUnit(0), *makeOwnedUnit(1)));
        }
    }

    WHEN("one Entity is a monster")
    {
        THEN("it is an enemy of every player, but not of other monsters")
        {
            REQUIRE(world.areEnemies(*makeMonster(), *makeOwnedUnit(0)));
            REQUIRE(world.areEnemies(*makeOwnedUnit(PlayerStore::maxPlayers - 1), *makeMonster()));
            REQUIRE_FALSE(world.areEnemies(*makeMonster(), *makeMonster()));
        }
    }

    WHEN("one Entity has no owner and is not a monster")
    {
        THEN("it is not an enemy of anything")
        {
            REQUIRE_FALSE(world.areEnemies(decoration, *makeOwnedUnit(0)));
            REQUIRE_FALSE(world.areEnemies(*makeMonster(), decoration));
            REQUIRE_FALSE(world.areEnemies(decoration, decoration));
        }
    }
}

}  // namespace TestWorld
