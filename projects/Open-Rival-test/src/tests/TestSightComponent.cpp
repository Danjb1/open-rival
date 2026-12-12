#include <catch2/catch_test_macros.hpp>

#include <memory>
#include <string>

#include "entity/Entity.h"
#include "entity/EntityType.h"
#include "entity/components/OwnerComponent.h"
#include "entity/components/SightComponent.h"
#include "game/World.h"

using namespace Rival;

namespace TestSightComponent {

constexpr int playerId = 1;
constexpr int sight = 2;
const MapNode startPos = { 2, 4 };
const MapNode newPos = { 6, 4 };

/** Minimal Entity, free of the components that would be required by a real Unit. */
class TestEntity : public Entity
{
public:
    TestEntity()
        : Entity(EntityType::Unknown, false)
    {
    }

    std::string getName() const override
    {
        return "test";
    }

    std::string getDebugName() const override
    {
        return "test";
    }
};

std::shared_ptr<TestEntity> makeEntity(bool hasOwner)
{
    auto entity = std::make_shared<TestEntity>();
    if (hasOwner)
    {
        entity->attach(std::make_shared<OwnerComponent>(playerId));
    }
    entity->attach(std::make_shared<SightComponent>(sight));
    return entity;
}

void removeFromWorld(World& world, const std::shared_ptr<TestEntity>& entity)
{
    world.removeEntity(entity);
    entity->removedFromWorld();
}

SCENARIO("SightComponent reveals the fog of war for its owner", "[components][sight-component]")
{
    GIVEN("A World")
    {
        World world(10, 10, false);
        const FogOfWar& fog = world.getFogOfWar(playerId);

        WHEN("an owned entity is added to the world")
        {
            auto entity = makeEntity(true);
            world.addEntity(entity, startPos);

            THEN("tiles in its sight are explored and visible to its owner")
            {
                REQUIRE(fog.isExplored(startPos));
                REQUIRE(fog.isVisible(startPos));
                REQUIRE(fog.isVisible({ 3, 4 }));
            }

            THEN("tiles are not revealed for other players")
            {
                REQUIRE(world.getFogOfWar(0).isExplored(startPos) == false);
            }

            AND_WHEN("the entity moves")
            {
                entity->setPos(newPos);

                THEN("tiles at the new position are visible immediately")
                {
                    REQUIRE(fog.isVisible(newPos));
                }

                THEN("tiles at the old position are still visible")
                {
                    REQUIRE(fog.isVisible(startPos));
                }

                AND_WHEN("just under 1 second passes")
                {
                    entity->update(SightComponent::fogReturnDelayMs - 1);

                    THEN("tiles at the old position are still visible")
                    {
                        REQUIRE(fog.isVisible(startPos));
                    }
                }

                AND_WHEN("1 second passes")
                {
                    entity->update(SightComponent::fogReturnDelayMs);

                    THEN("tiles at the old position are no longer visible, but remain explored")
                    {
                        REQUIRE(fog.isVisible(startPos) == false);
                        REQUIRE(fog.isExplored(startPos));
                        REQUIRE(fog.isVisible(newPos));
                    }
                }

                AND_WHEN("the entity is removed from the world")
                {
                    removeFromWorld(world, entity);

                    THEN("no tiles are visible, without any delay")
                    {
                        REQUIRE(fog.isVisible(startPos) == false);
                        REQUIRE(fog.isVisible(newPos) == false);
                    }
                }
            }

            AND_WHEN("the entity is removed from the world")
            {
                removeFromWorld(world, entity);

                THEN("tiles in its sight are no longer visible, but remain explored")
                {
                    REQUIRE(fog.isVisible(startPos) == false);
                    REQUIRE(fog.isExplored(startPos));
                }
            }
        }

        WHEN("a entity with no owner is added to the world")
        {
            world.addEntity(makeEntity(false), startPos);

            THEN("no tiles are revealed")
            {
                REQUIRE(fog.isExplored(startPos) == false);
            }
        }
    }
}

}  // namespace TestSightComponent
