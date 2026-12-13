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
    if (!shouldLookForTarget())
    {
        stopListening();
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
    world->addProximityListener(std::dynamic_pointer_cast<ProximityListener>(shared_from_this()), listeningPos, range);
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
    for (const auto& candidate : world->getMutableEntitiesInRadius(entity->getPos(), range))
    {
        // TODO: Target buildings once attacking buildings is supported
        if (!candidate->as<Unit>() || !world->areEnemies(*entity, *candidate) || !attackComp->isValidTarget(candidate))
        {
            continue;
        }

        if (candidate->getId() == ignoredEntityId && candidate->getPos() == ignoredEntityPos)
        {
            continue;
        }

        const int distance = MapUtils::getLogicalDistance(entity->getPos(), candidate->getPos());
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
