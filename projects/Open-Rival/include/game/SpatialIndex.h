#pragma once

#include <map>
#include <memory>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#include "game/MapUtils.h"
#include "utils/CollectionUtils.h"

namespace Rival {

class ProximityListener;

/** Simplified Entity representation used by SpatialIndex. */
class SpatialEntity
{
public:
    SpatialEntity(int id, const MapNode& pos, bool isBig = false)
        : id(id)
        , pos(pos)
        , isBig(isBig)
    {
    }

private:
    int id;
    MapNode pos;
    bool isBig;

    friend class SpatialIndex;
};

/** Class responsible for efficient indexing and retrieval of Entities using spatial partitioning.
 * This class uses its own internal Entity representation to keep it lightweight.
 * The SpatialIndex does not own the Entities; it just indexes them. To ensure correctness, the Entity owner must call
 * the appropriate methods whenever an Entity is added to / removed from the world, or moves between tiles.
 *
 * Entity IDs are always returned in ascending order. Having a deterministic order is important so that all clients
 * simulate the game in the exact same way. */
class SpatialIndex
{
public:
    /** Creates a SpatialIndex for the given world size. */
    SpatialIndex(int width, int height);

    /** Adds an Entity to the SpatialIndex. */
    void addEntity(const SpatialEntity& entity);

    /** Removes an Entity from the SpatialIndex. */
    void removeEntity(int entityId);

    /** Informs the SpatialIndex that an Entity has moved to a new tile.
     * This must be called for every movement, otherwise the spatial index will be incorrect! */
    void moveEntity(int entityId, const MapNode& newPos);

    /** Gets the IDs of all Entities occupying the given tile.
     * This includes big Entities (e.g. buildings) that are positioned at a neighboring tile but cover this one. */
    std::vector<int> getEntitiesAt(const MapNode& pos) const;

    /** Gets the IDs of all Entities within a radius of the given tile. */
    std::vector<int> getEntitiesInRadius(const MapNode& pos, int radius) const;

    /** Registers a listener to be notified of Entities within a radius of the given tile.
     * If the listener is already registered, its previous position and radius are replaced. */
    void addProximityListener(std::weak_ptr<ProximityListener> listener, const MapNode& pos, int radius);

    /** Unregisters a listener. This should be called before the listener is destroyed. */
    void removeProximityListener(std::weak_ptr<ProximityListener> listener);

    /** Notifies all listeners that have the given Entity within their radius.
     * This must be called whenever an Entity spawns or moves. It is not called automatically, because Entities added
     * to the spatial index may not be fully initialized. */
    void emitProximityEvent(int entityId);

private:
    /** The area that a ProximityListener is interested in. */
    struct ProximityArea
    {
        MapNode pos;
        int radius = 0;
    };

    /** A section of the map. */
    class Chunk
    {
    public:
        void addEntity(int entityId);
        void removeEntity(int entityId);
        std::vector<int> getEntityIds() const;

    public:
        /** Listeners whose area may overlap this chunk. */
        WeakPtrSet<ProximityListener> proximityListeners;

    private:
        std::unordered_set<int> entityIds;
    };

    /** Finds Entities whose own position is exactly the given tile, and appends their IDs to `foundEntityIds`. */
    void findEntitiesPositionedAt(const MapNode& pos, bool bigOnly, std::vector<int>& foundEntityIds) const;

    Chunk* getChunk(int chunkX, int chunkY);
    const Chunk* getChunk(int chunkX, int chunkY) const;
    Chunk* getChunkAt(const MapNode& pos);
    const Chunk* getChunkAt(const MapNode& pos) const;
    std::vector<Chunk*> getChunksInRadius(const MapNode& pos, int radius);
    std::vector<const Chunk*> getChunksInRadius(const MapNode& pos, int radius) const;

private:
    static constexpr int chunkWidth = 8;
    static constexpr int chunkHeight = 8;

    int width;
    int height;
    int numChunksX;
    int numChunksY;
    std::vector<Chunk> chunks;
    std::unordered_map<int, SpatialEntity> entities;

    /** Areas of all registered listeners.
     * This serves purely as a lookup and should not be iterated over, as that would not be deterministic. */
    std::map<std::weak_ptr<ProximityListener>, ProximityArea, std::owner_less<>> proximityAreas;
};

}  // namespace Rival
