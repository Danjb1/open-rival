#include <catch2/catch_test_macros.hpp>

#include <memory>
#include <random>

#include "entity/Building.h"
#include "entity/Projectile.h"
#include "entity/Unit.h"
#include "entity/components/HealthComponent.h"
#include "entity/components/ProjectileMovementComponent.h"
#include "game/World.h"
#include "mocks/MockAudioSystem.h"
#include "utils/EntityTestUtils.h"

using namespace Rival;

namespace TestProjectileMovementComponent {

SCENARIO("Projectiles damage buildings", "[components][projectile-movement-component]")
{
    GIVEN("A building")
    {
        World world(10, 10, false);

        auto building = std::make_shared<Building>(BuildingType::Castle, "Castle");
        building->attach(std::make_shared<HealthComponent>(100));
        world.addEntity(building, 4, 4);

        EntityTestUtils::MockAudioStore audioStore;
        MockAudioSystem audioSystem;

        AttackDef attackDef;
        attackDef.damage = 10;
        attackDef.accuracy = 100;

        // The projectile is spawned next to its target, so it arrives immediately
        auto projectile = std::make_shared<Projectile>(attackDef, /* attackerId = */ -1);
        projectile->attach(std::make_shared<ProjectileMovementComponent>(
                audioStore, audioSystem, MapNode { 4, 4 }, nullptr, std::make_shared<std::mt19937>(), nullptr));

        WHEN("a projectile hits the building")
        {
            world.addEntity(projectile, 4, 5);

            THEN("the building is damaged")
            {
                REQUIRE(building->getComponent<HealthComponent>()->getHealth() == 90);
            }
        }

        WHEN("a projectile hits a tile containing the building and a unit")
        {
            std::shared_ptr<Unit> unit = EntityTestUtils::makeUnit();
            world.addEntity(unit, 4, 4);
            world.addEntity(projectile, 4, 5);

            THEN("only the unit is damaged")
            {
                REQUIRE(unit->getComponent<HealthComponent>()->getHealth() == 90);
                REQUIRE(building->getComponent<HealthComponent>()->getHealth() == 100);
            }
        }
    }
}

}  // namespace TestProjectileMovementComponent
