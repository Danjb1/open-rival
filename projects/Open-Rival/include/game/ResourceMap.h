#pragma once

#include <cstdint>  // std::uint8_t
#include <unordered_map>
#include <vector>

#include "game/MapUtils.h"

namespace Rival {

enum class ResourceType : std::uint8_t
{
    Gold,
    Wood,
    Food
};

/**
 * A source of resources that can be gathered (a gold tile, a tree or a cropland tile).
 */
struct Resource
{
    static constexpr int noEntity = -1;

    /** Number of times a gold tile can be mined. */
    static constexpr int fullGoldQuantity = 3;

    ResourceType type;
    MapNode pos;

    /** ID of the Entity providing this resource (trees only), or `noEntity` for tile resources. */
    int entityId = noEntity;

    /** Number of times this resource can still be gathered (gold only). */
    int quantity = 0;

    /** ID of the gatherer this resource is allocated to, or `noEntity` if it is available. */
    int gathererId = noEntity;

    bool isAvailable() const
    {
        return gathererId == noEntity;
    }
};

/**
 * Tracks all gatherable resources in the world.
 *
 * Each tile holds at most one resource, so resources are identified by their position.
 */
class ResourceMap
{
public:
    /** Adds a resource. Any existing resource at the same position is replaced. */
    void addResource(ResourceType type, const MapNode& pos, int entityId = Resource::noEntity, int quantity = 0);

    /** Removes the resource at the given position, if present. */
    void removeResource(const MapNode& pos);

    /** Gets the resource at the given position, or nullptr. Not safe for long-term storage. */
    const Resource* getResource(const MapNode& pos) const;

    /** Gets all resources of the given type. */
    std::vector<const Resource*> getResources(ResourceType type) const;

    /**
     * Finds the nearest available resource of the given type, or nullptr if there are none.
     *
     * Ties are broken by position so the result does not depend on iteration order.
     */
    const Resource* getNearestAvailableResource(ResourceType type, const MapNode& from) const;

    /**
     * Allocates the resource at the given position to a gatherer, making it unavailable to others.
     *
     * Returns false if there is no resource there, or it is allocated to a different gatherer.
     */
    bool allocateResource(const MapNode& pos, int gathererId);

    /** Makes the resource at the given position available again, if it is allocated to the given gatherer. */
    void releaseResource(const MapNode& pos, int gathererId);

private:
    std::unordered_map<MapNode, Resource>& getResourcesOfType(ResourceType type);
    const std::unordered_map<MapNode, Resource>& getResourcesOfType(ResourceType type) const;

    /** Finds the resource at the given position, of any type. */
    Resource* findResource(const MapNode& pos);

private:
    std::unordered_map<MapNode, Resource> goldResources;
    std::unordered_map<MapNode, Resource> woodResources;
    std::unordered_map<MapNode, Resource> foodResources;
};

}  // namespace Rival
