#include "entity/components/AutoTargetComponent.h"

#include <limits>

#include "entity/Entity.h"
#include "entity/Unit.h"
#include "entity/components/AttackComponent.h"
#include "entity/components/MovementComponent.h"
#include "game/World.h"

namespace Rival {

const std::string AutoTargetComponent::key = "autoTarget";

AutoTargetComponent::AutoTargetComponent(int range)
    : EntityComponent(key)
    , range(range)
{
}

void AutoTargetComponent::onEntityFirstAddedToWorld(World*)
{
    weakAttackComp = entity->getComponentWeak<AttackComponent>(AttackComponent::key);
    weakMovementComp = entity->getComponentWeak<MovementComponent>(MovementComponent::key);

    if (auto attackComp = weakAttackComp.lock())
    {
        attackComp->addListener(std::dynamic_pointer_cast<AttackListener>(shared_from_this()));
    }
}

void AutoTargetComponent::onEntityRemovedFromWorld(World*)
{
    stopListening();
}

void AutoTargetComponent::destroy()
{
    stopListening();

    if (auto attackComp = weakAttackComp.lock())
    {
        attackComp->removeListener(std::dynamic_pointer_cast<AttackListener>(shared_from_this()));
    }
}

void AutoTargetComponent::update(int)
{
    // Only respond to attacks that happened since our last update
    const int attackerId = pendingAttackerId;
    pendingAttackerId = -1;

    if (!shouldLookForTarget())
    {
        stopListening();
        return;
    }

    if (attackerId != -1 && tryCounterattack(attackerId))
    {
        return;
    }

    if (!isListening || listeningPos != entity->getPos())
    {
        // We have just become idle, so look for any enemies that are already in range
        startListening();
        isScanRequested = true;
    }

    if (isScanRequested)
    {
        isScanRequested = false;
        tryAcquireTarget();
    }
}

void AutoTargetComponent::onProximityEvent(int entityId)
{
    const Entity* other = entity->getWorld()->getEntity(entityId);
    if (other && entity->getWorld()->areEnemies(*entity, *other))
    {
        // Wait until our next update, so that we pick the nearest enemy regardless of the order in which they moved
        isScanRequested = true;
    }
}

void AutoTargetComponent::onAttacked(int attackerId)
{
    const World* world = entity->getWorld();
    const Entity* attacker = world ? world->getEntity(attackerId) : nullptr;
    if (!attacker)
    {
        // Attacker no longer exists
        return;
    }

    const Entity* pendingAttacker = world->getEntity(pendingAttackerId);
    if (!pendingAttacker)
    {
        // No-one else has attacked us, so this becomes our new target
        pendingAttackerId = attackerId;
        return;
    }

    // Prefer the nearest attacker.
    // Ties are resolved by ID so that the result is deterministic.
    const int newDistance = MapUtils::getLogicalDistance(entity->getPos(), attacker->getPos());
    const int pendingDistance = MapUtils::getLogicalDistance(entity->getPos(), pendingAttacker->getPos());
    if (newDistance < pendingDistance || (newDistance == pendingDistance && attackerId < pendingAttackerId))
    {
        pendingAttackerId = attackerId;
    }
}

void AutoTargetComponent::onTargetUnreachable(const Entity& target)
{
    ignoredEntityId = target.getId();
    ignoredEntityPos = target.getPos();
}

bool AutoTargetComponent::shouldLookForTarget() const
{
    // Don't look for targets when busy
    const Unit* unit = entity->as<Unit>();
    if (!unit || unit->getState() != UnitState::Idle)
    {
        return false;
    }

    // Don't look for new targets when on an attack cooldown
    const auto attackComp = weakAttackComp.lock();
    if (!attackComp || attackComp->hasValidCurrentOrRequestedTarget())
    {
        return false;
    }

    // Don't look for new targets if we were just told to move (but haven't started moving yet)
    const auto movementComp = weakMovementComp.lock();
    return !movementComp || movementComp->getRoute().isEmpty();
}

void AutoTargetComponent::startListening()
{
    World* world = entity->getWorld();
    if (!world)
    {
        return;
    }

    listeningPos = entity->getPos();
    world->addProximityListener(std::dynamic_pointer_cast<ProximityListener>(shared_from_this()),
            listeningPos,
            MapUtils::getAutoTargetSearchRadius(range));
    isListening = true;
}

void AutoTargetComponent::stopListening()
{
    if (!isListening)
    {
        return;
    }

    if (World* world = entity->getWorld())
    {
        world->removeProximityListener(std::dynamic_pointer_cast<ProximityListener>(shared_from_this()));
    }
    isListening = false;
}

bool AutoTargetComponent::isValidTarget(std::shared_ptr<const Entity> candidate) const
{
    const auto attackComp = weakAttackComp.lock();

    // TODO: Target buildings once attacking buildings is supported
    if (!attackComp || !candidate || !candidate->as<Unit>() || !entity->getWorld()->areEnemies(*entity, *candidate)
            || !attackComp->isValidTarget(candidate))
    {
        return false;
    }

    return candidate->getId() != ignoredEntityId || candidate->getPos() != ignoredEntityPos;
}

bool AutoTargetComponent::tryCounterattack(int attackerId)
{
    const auto attackComp = weakAttackComp.lock();
    World* world = entity->getWorld();
    if (!attackComp || !world)
    {
        return false;
    }

    std::shared_ptr<Entity> attacker = world->getMutableEntityShared(attackerId);
    if (!isValidTarget(attacker))
    {
        return false;
    }

    attackComp->setTargetEntity(attacker);
    return true;
}

void AutoTargetComponent::tryAcquireTarget()
{
    const auto attackComp = weakAttackComp.lock();
    World* world = entity->getWorld();
    if (!attackComp || !world)
    {
        return;
    }

    std::shared_ptr<Entity> bestTarget;
    int bestDistance = std::numeric_limits<int>::max();

    // Pick the nearest candidate.
    // Candidates are sorted by ID, so ties are always resolved in the same way.
    const MapNode& pos = entity->getPos();
    for (const auto& candidate : world->getMutableEntitiesInRadius(pos, MapUtils::getAutoTargetSearchRadius(range)))
    {
        if (!MapUtils::isInAutoTargetRange(pos, candidate->getPos(), range) || !isValidTarget(candidate))
        {
            continue;
        }

        const int distance = MapUtils::getLogicalDistance(pos, candidate->getPos());
        if (distance < bestDistance)
        {
            bestTarget = candidate;
            bestDistance = distance;
        }
    }

    if (bestTarget)
    {
        attackComp->setTargetEntity(bestTarget);
    }
}

}  // namespace Rival
