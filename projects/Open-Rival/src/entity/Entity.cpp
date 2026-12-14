#include "entity/Entity.h"

#include <stdexcept>

#include "game/World.h"

namespace Rival {

Entity::Entity(EntityType entityType, bool isBig)
    : entityType(entityType)
    , bIsBig(isBig)
    , pos({ -1, -1 })
    , world(nullptr)
    , deleted(false)
    , moved(true)
    , id(-1)
{
}

void Entity::attach(std::shared_ptr<EntityComponent> component)
{
    component->onAttach(this);
    components.insert({ component->getKey(), component });
}

void Entity::addedToWorld(World* newWorld, int newId, MapNode newPos)
{
    const bool isFirstTime = (id == -1);

    world = newWorld;
    id = newId;
    pos = newPos;

    if (isFirstTime)
    {
        for (const auto& kv : components)
        {
            const auto& component = kv.second;
            component->onEntityFirstAddedToWorld(world);
        }
    }

    for (const auto& kv : components)
    {
        const auto& component = kv.second;
        component->onEntityAddedToWorld(world);
    }

    onReady();
}

void Entity::removedFromWorld()
{
    for (const auto& kv : components)
    {
        const auto& component = kv.second;
        component->onEntityRemovedFromWorld(world);
    }

    onRemovedFromWorld();
}

void Entity::earlyUpdate()
{
    moved = false;
}

void Entity::update(int delta)
{
    if (isDeleted())
    {
        return;
    }

    for (auto it = components.cbegin(); it != components.cend();)
    {
        const auto& component = it->second;
        if (component->isDeleted())
        {
            // Clean up deleted components
            component->destroy();
            it = components.erase(it);
            continue;
        }

        component->update(delta);
        ++it;
    }
}

void Entity::destroy()
{
    onDestroy();

    // Destroy all components
    for (const auto& kv : components)
    {
        const auto& component = kv.second;
        component->destroy();
    }

    components.clear();
}

void Entity::setPos(const MapNode& newPos)
{
    pos = newPos;
    if (world)
    {
        world->onEntityMoved(id, newPos);

        for (const auto& kv : components)
        {
            const auto& component = kv.second;
            component->onEntityMoved();
        }
    }
    moved = true;
}

EntityComponent* Entity::findComponent(const std::string& key) const
{
    const auto iter = components.find(key);
    return iter == components.cend() ? nullptr : iter->second.get();
}

std::shared_ptr<EntityComponent> Entity::findComponentShared(const std::string& key) const
{
    const auto iter = components.find(key);
    return iter == components.cend() ? std::shared_ptr<EntityComponent>() : iter->second;
}

void Entity::throwComponentNotFound(const std::string& key)
{
    throw std::runtime_error("No component found with key: " + key);
}

}  // namespace Rival
