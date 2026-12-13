#include <catch2/catch_test_macros.hpp>

#include <memory>

#include "entity/Unit.h"
#include "entity/components/AttackComponent.h"
#include "entity/components/HealthComponent.h"
#include "entity/components/RestComponent.h"
#include "game/AttackDef.h"
#include "game/World.h"
#include "utils/EntityTestUtils.h"
#include "utils/TimeUtils.h"

using namespace Rival;

namespace TestRestComponent {

constexpr int playerId = 0;
constexpr int enemyPlayerId = 1;

/** Creates a unit whose attacks never land during these tests. */
std::shared_ptr<Unit> makeUnit(int player)
{
    static EntityTestUtils::UnitConfig cfg = [] {
        EntityTestUtils::UnitConfig c;
        c.animations.insert({ UnitAnimationType::Attacking, Animation(0, 3, 100000) });
        return c;
    }();
    return EntityTestUtils::makeUnit(cfg, player);
}

void updateFor(Unit& unit, int ms)
{
    for (int elapsed = 0; elapsed < ms; elapsed += TimeUtils::timeStepMs)
    {
        unit.update(TimeUtils::timeStepMs);
    }
}

SCENARIO("RestComponent restores health while idle", "[components][rest-component]")
{
    GIVEN("A damaged unit with a RestComponent")
    {
        World world(20, 20, false);
        std::shared_ptr<Unit> unit = makeUnit(playerId);
        unit->attach(std::make_shared<RestComponent>());
        world.addEntity(unit, { 5, 5 });

        HealthComponent* healthComp = unit->requireComponent<HealthComponent>(HealthComponent::key);
        healthComp->addHealth(-50);

        WHEN("the unit is idle for a while")
        {
            updateFor(*unit, 10 * RestComponent::msPerHealthPoint);

            THEN("it restores health")
            {
                REQUIRE(healthComp->getHealth() == 60);
            }
        }

        WHEN("the unit is idle for a long time")
        {
            updateFor(*unit, 100 * RestComponent::msPerHealthPoint);

            THEN("its health does not exceed the maximum")
            {
                REQUIRE(healthComp->getHealth() == healthComp->getMaxHealth());
            }
        }

        WHEN("the unit has an attack target")
        {
            AttackDef attackDef;
            attackDef.range = 1;
            AttackComponent* attackComp = unit->requireComponent<AttackComponent>(AttackComponent::key);
            attackComp->registerAttack(&attackDef);

            std::shared_ptr<Unit> enemy = makeUnit(enemyPlayerId);
            world.addEntity(enemy, { 6, 5 });
            attackComp->setTargetEntity(enemy);
            updateFor(*unit, 10 * RestComponent::msPerHealthPoint);

            THEN("it does not restore health")
            {
                REQUIRE(healthComp->getHealth() == 50);
            }
        }
    }
}

}  // namespace TestRestComponent
