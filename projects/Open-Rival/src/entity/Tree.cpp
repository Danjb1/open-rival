#include "entity/Tree.h"

#include "game/World.h"

namespace Rival {

std::string Tree::getName() const
{
    // This is never displayed in-game
    return getDebugName();
}

std::string Tree::getDebugName() const
{
    return "Tree (" + std::to_string(id) + ")";
}

void Tree::onReady()
{
    world->getMutableResourceMap().addResource(ResourceType::Wood, pos, id);
}

void Tree::onRemovedFromWorld()
{
    ResourceMap& resourceMap = world->getMutableResourceMap();
    const Resource* resource = resourceMap.getResource(pos);
    if (resource && resource->entityId == id)
    {
        resourceMap.removeResource(pos);
    }
}

}  // namespace Rival
