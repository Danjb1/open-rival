#include "game/ResourceMap.h"

#include <utility>  // std::as_const

namespace Rival {

void ResourceMap::addResource(ResourceType type, const MapNode& pos, int entityId, int quantity)
{
    removeResource(pos);
    getResourcesOfType(type)[pos] = { type, pos, entityId, quantity };
}

void ResourceMap::removeResource(const MapNode& pos)
{
    goldResources.erase(pos);
    woodResources.erase(pos);
    foodResources.erase(pos);
}

const Resource* ResourceMap::getResource(const MapNode& pos) const
{
    return const_cast<ResourceMap*>(this)->findResource(pos);
}

std::vector<const Resource*> ResourceMap::getResources(ResourceType type) const
{
    std::vector<const Resource*> result;
    for (const auto& [pos, resource] : getResourcesOfType(type))
    {
        result.push_back(&resource);
    }
    return result;
}

const Resource* ResourceMap::getNearestAvailableResource(ResourceType type, const MapNode& from) const
{
    const Resource* nearest = nullptr;
    int nearestDistance = 0;

    for (const auto& [pos, resource] : getResourcesOfType(type))
    {
        if (!resource.isAvailable())
        {
            continue;
        }

        const int distance = MapUtils::getTileDistance(from, pos);
        const bool isTiebreakWinner = nearest && distance == nearestDistance
                && (pos.y < nearest->pos.y || (pos.y == nearest->pos.y && pos.x < nearest->pos.x));

        if (!nearest || distance < nearestDistance || isTiebreakWinner)
        {
            nearest = &resource;
            nearestDistance = distance;
        }
    }

    return nearest;
}

bool ResourceMap::allocateResource(const MapNode& pos, int gathererId)
{
    Resource* resource = findResource(pos);
    if (!resource || (!resource->isAvailable() && resource->gathererId != gathererId))
    {
        return false;
    }

    resource->gathererId = gathererId;
    return true;
}

void ResourceMap::releaseResource(const MapNode& pos, int gathererId)
{
    Resource* resource = findResource(pos);
    if (resource && resource->gathererId == gathererId)
    {
        resource->gathererId = Resource::noEntity;
    }
}

std::unordered_map<MapNode, Resource>& ResourceMap::getResourcesOfType(ResourceType type)
{
    // Use the const version of the method
    return const_cast<std::unordered_map<MapNode, Resource>&>(std::as_const(*this).getResourcesOfType(type));
}

const std::unordered_map<MapNode, Resource>& ResourceMap::getResourcesOfType(ResourceType type) const
{
    switch (type)
    {
    case ResourceType::Gold:
        return goldResources;
    case ResourceType::Wood:
        return woodResources;
    case ResourceType::Food:
    default:
        return foodResources;
    }
}

Resource* ResourceMap::findResource(const MapNode& pos)
{
    for (auto* resources : { &goldResources, &woodResources, &foodResources })
    {
        const auto it = resources->find(pos);
        if (it != resources->end())
        {
            return &it->second;
        }
    }
    return nullptr;
}

}  // namespace Rival
