#include <catch2/catch_test_macros.hpp>

#include <memory>
#include <random>

#include "entity/Unit.h"
#include "entity/components/AttackComponent.h"
#include "entity/components/AutoTargetComponent.h"
#include "game/AttackUtils.h"
#include "game/World.h"
#include "utils/EntityTestUtils.h"
#include "utils/TimeUtils.h"

using namespace Rival;

namespace TestAutoTargetComponent {

constexpr int playerId = 0;
constexpr int enemyPlayerId = 1;
constexpr int range = 3;

const MapNode attackerPos { 5, 5 };
const MapNode adjacentPos { 6, 5 };
const MapNode nearbyPos { 8, 5 };  // In range, but not adjacent
const MapNode distantPos { 5, 15 };

/** Creates a Unit with a melee attack and an AutoTargetComponent, and adds it to the world. */
std::shared_ptr<Unit> addAttacker(World& world, const AttackDef& attackDef)
{
    std::shared_ptr<Unit> attacker = EntityTestUtils::makeUnit(playerId);
    attacker->attach(std::make_shared<AutoTargetComponent>(range));
    world.addEntity(attacker, attackerPos);
    attacker->requireComponent<AttackComponent>(AttackComponent::key)->registerAttack(&attackDef);
    return attacker;
}

void updateAttacker(Unit& attacker)
{
    // The AutoTargetComponent picks a target, then the AttackComponent starts the attack
    for (int i = 0; i < 3; ++i)
    {
        attacker.update(TimeUtils::timeStepMs);
    }
}

AttackDef makeMeleeAttack()
{
    AttackDef attackDef;
    attackDef.range = 1;
    return attackDef;
}

SCENARIO("AutoTargetComponent attacks enemies within range", "[components][auto-target-component]")
{
    GIVEN("A World")
    {
        World world(20, 20, false);
        const AttackDef attackDef = makeMeleeAttack();

        WHEN("an idle unit has an enemy within range")
        {
            world.addEntity(EntityTestUtils::makeUnit(enemyPlayerId), adjacentPos);
            std::shared_ptr<Unit> attacker = addAttacker(world, attackDef);
            updateAttacker(*attacker);

            THEN("it attacks the enemy")
            {
                REQUIRE(attacker->getState() == UnitState::Attacking);
            }
        }

        WHEN("an idle unit has only a friendly unit within range")
        {
            world.addEntity(EntityTestUtils::makeUnit(playerId), adjacentPos);
            std::shared_ptr<Unit> attacker = addAttacker(world, attackDef);
            updateAttacker(*attacker);

            THEN("it does not attack")
            {
                REQUIRE(attacker->getState() == UnitState::Idle);
            }
        }

        WHEN("an idle unit has an enemy outside its range")
        {
            std::shared_ptr<Unit> enemy = EntityTestUtils::makeUnit(enemyPlayerId);
            world.addEntity(enemy, distantPos);
            std::shared_ptr<Unit> attacker = addAttacker(world, attackDef);
            updateAttacker(*attacker);

            THEN("it does not attack")
            {
                REQUIRE(attacker->getState() == UnitState::Idle);
                REQUIRE_FALSE(attacker->requireComponent<AttackComponent>(AttackComponent::key)
                                ->hasValidCurrentOrRequestedTarget());
            }

            AND_WHEN("the enemy moves into range")
            {
                enemy->setPos(adjacentPos);
                updateAttacker(*attacker);

                THEN("it attacks the enemy")
                {
                    REQUIRE(attacker->getState() == UnitState::Attacking);
                }
            }
        }

        WHEN("an idle unit has multiple enemies within range")
        {
            // Add the further enemy first, so that it has the lower ID
            world.addEntity(EntityTestUtils::makeUnit(enemyPlayerId), nearbyPos);
            world.addEntity(EntityTestUtils::makeUnit(enemyPlayerId), adjacentPos);
            std::shared_ptr<Unit> attacker = addAttacker(world, attackDef);
            updateAttacker(*attacker);

            THEN("it attacks the nearest enemy, without moving")
            {
                REQUIRE(attacker->getState() == UnitState::Attacking);
            }
        }
    }
}

SCENARIO("AutoTargetComponent ignores enemies it could not reach, until they move",
        "[components][auto-target-component]")
{
    GIVEN("A unit that has failed to reach an enemy within range")
    {
        World world(20, 20, false);
        const AttackDef attackDef = makeMeleeAttack();

        std::shared_ptr<Unit> enemy = EntityTestUtils::makeUnit(enemyPlayerId);
        world.addEntity(enemy, nearbyPos);
        std::shared_ptr<Unit> attacker = addAttacker(world, attackDef);
        attacker->requireComponent<AutoTargetComponent>(AutoTargetComponent::key)->onTargetUnreachable(*enemy);

        WHEN("the unit is idle")
        {
            updateAttacker(*attacker);

            THEN("it does not target the enemy again")
            {
                REQUIRE(attacker->getState() == UnitState::Idle);
                REQUIRE_FALSE(attacker->requireComponent<AttackComponent>(AttackComponent::key)
                                ->hasValidCurrentOrRequestedTarget());
            }

            AND_WHEN("the enemy moves")
            {
                enemy->setPos(adjacentPos);
                updateAttacker(*attacker);

                THEN("it attacks the enemy")
                {
                    REQUIRE(attacker->getState() == UnitState::Attacking);
                }
            }
        }
    }
}

SCENARIO("AutoTargetComponent does not replace an existing target", "[components][auto-target-component]")
{
    GIVEN("A unit that has been told to attack a distant enemy")
    {
        World world(20, 20, false);
        world.onAllEntitiesCreated();
        const AttackDef attackDef = makeMeleeAttack();

        std::shared_ptr<Unit> distantEnemy = EntityTestUtils::makeUnit(enemyPlayerId);
        world.addEntity(distantEnemy, distantPos);
        std::shared_ptr<Unit> attacker = addAttacker(world, attackDef);
        attacker->requireComponent<AttackComponent>(AttackComponent::key)->setTargetEntity(distantEnemy);

        WHEN("another enemy is adjacent")
        {
            world.addEntity(EntityTestUtils::makeUnit(enemyPlayerId), adjacentPos);
            updateAttacker(*attacker);

            THEN("it keeps moving towards its original target")
            {
                REQUIRE(attacker->getState() == UnitState::Moving);
            }
        }
    }
}

SCENARIO("AutoTargetComponent counterattacks when attacked", "[components][auto-target-component]")
{
    GIVEN("An idle unit")
    {
        World world(20, 20, false);
        world.onAllEntitiesCreated();
        const AttackDef attackDef = makeMeleeAttack();
        std::shared_ptr<Unit> attacker = addAttacker(world, attackDef);

        WHEN("it is damaged by an enemy outside its range")
        {
            std::shared_ptr<Unit> enemy = EntityTestUtils::makeUnit(enemyPlayerId);
            world.addEntity(enemy, distantPos);
            std::mt19937 randomizer;
            AttackUtils::tryApplyAttack(attackDef, *attacker, enemy->getId(), randomizer);
            updateAttacker(*attacker);

            THEN("it moves to attack the enemy")
            {
                REQUIRE(attacker->getState() == UnitState::Moving);
            }
        }

        WHEN("it is attacked by a friendly unit")
        {
            std::shared_ptr<Unit> friendly = EntityTestUtils::makeUnit(playerId);
            world.addEntity(friendly, distantPos);
            attacker->requireComponent<AutoTargetComponent>(AutoTargetComponent::key)->onAttacked(friendly->getId());
            updateAttacker(*attacker);

            THEN("it does not attack")
            {
                REQUIRE(attacker->getState() == UnitState::Idle);
            }
        }

        WHEN("it is attacked by multiple enemies at once")
        {
            // Notify of the further enemy first, so that it would win if the order mattered
            std::shared_ptr<Unit> distantEnemy = EntityTestUtils::makeUnit(enemyPlayerId);
            world.addEntity(distantEnemy, distantPos);
            std::shared_ptr<Unit> adjacentEnemy = EntityTestUtils::makeUnit(enemyPlayerId);
            world.addEntity(adjacentEnemy, adjacentPos);
            auto autoTargetComp = attacker->requireComponent<AutoTargetComponent>(AutoTargetComponent::key);
            autoTargetComp->onAttacked(distantEnemy->getId());
            autoTargetComp->onAttacked(adjacentEnemy->getId());
            updateAttacker(*attacker);

            THEN("it attacks the nearest enemy")
            {
                REQUIRE(attacker->getState() == UnitState::Attacking);
            }
        }
    }

    GIVEN("A unit that has been told to attack a distant enemy")
    {
        World world(20, 20, false);
        world.onAllEntitiesCreated();
        const AttackDef attackDef = makeMeleeAttack();

        std::shared_ptr<Unit> distantEnemy = EntityTestUtils::makeUnit(enemyPlayerId);
        world.addEntity(distantEnemy, distantPos);
        std::shared_ptr<Unit> attacker = addAttacker(world, attackDef);
        attacker->requireComponent<AttackComponent>(AttackComponent::key)->setTargetEntity(distantEnemy);

        WHEN("it is attacked by an adjacent enemy")
        {
            std::shared_ptr<Unit> adjacentEnemy = EntityTestUtils::makeUnit(enemyPlayerId);
            world.addEntity(adjacentEnemy, adjacentPos);
            attacker->requireComponent<AutoTargetComponent>(AutoTargetComponent::key)
                    ->onAttacked(adjacentEnemy->getId());
            updateAttacker(*attacker);

            THEN("it keeps moving towards its original target")
            {
                REQUIRE(attacker->getState() == UnitState::Moving);
            }
        }
    }
}

}  // namespace TestAutoTargetComponent
