#include "entity/components/SightComponent.h"

#include "entity/Entity.h"
#include "entity/components/OwnerComponent.h"
#include "game/FogOfWar.h"
#include "game/World.h"

namespace Rival {

const std::string SightComponent::key = "sight";

SightComponent::SightComponent(int sight)
    : EntityComponent(key)
    , sight(sight)
{
}

void SightComponent::onEntityAddedToWorld(World* world)
{
    const OwnerComponent* ownerComponent = entity->getComponent<OwnerComponent>();
    if (!ownerComponent)
    {
        return;
    }

    fog = &world->getMutableFogOfWar(ownerComponent->getPlayerId());
    sightPos = entity->getPos();
    fog->addSight(sightPos, sight);
}

void SightComponent::onEntityRemovedFromWorld(World*)
{
    if (!fog)
    {
        return;
    }

    for (const PendingRemoval& pendingRemoval : pendingRemovals)
    {
        fog->removeSight(pendingRemoval.pos, sight);
    }
    pendingRemovals.clear();

    fog->removeSight(sightPos, sight);
    fog = nullptr;
}

void SightComponent::onEntityMoved()
{
    if (!fog)
    {
        return;
    }

    pendingRemovals.push_back({ sightPos, fogReturnDelayMs });
    sightPos = entity->getPos();
    fog->addSight(sightPos, sight);
}

void SightComponent::update(int delta)
{
    for (PendingRemoval& pendingRemoval : pendingRemovals)
    {
        pendingRemoval.timeRemainingMs -= delta;
    }

    while (!pendingRemovals.empty() && pendingRemovals.front().timeRemainingMs <= 0)
    {
        fog->removeSight(pendingRemovals.front().pos, sight);
        pendingRemovals.pop_front();
    }
}

}  // namespace Rival
