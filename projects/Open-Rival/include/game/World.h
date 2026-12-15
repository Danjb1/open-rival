#pragma once

#include <memory>
#include <unordered_map>
#include <vector>

#include "entity/Entity.h"
#include "game/FogOfWar.h"
#include "game/MapUtils.h"
#include "game/PassabilityMap.h"
#include "game/PlayerState.h"
#include "game/ResourceMap.h"
#include "game/SpatialIndex.h"
#include "game/Tile.h"
#include "utils/EntityUtils.h"

namespace Rival {

class Entity;
class ProximityListener;

/**
 * An Entity that is waiting to be added to the map.
 */
struct PendingEntity
{
    std::shared_ptr<Entity> entity;
    int x = 0;
    int y = 0;
    bool isLocal = false;
};

/**
 * The game world.
 *
 * Contains map data and entities.
 */
class World : public EntityContainer
{
public:
    World(int width, int height, bool wilderness);
    World(int width, int height, bool wilderness, std::vector<Tile> tiles);
    virtual ~World() = default;

    // Begin EntityContainer override
    void forEachMutableEntity(const std::function<void(std::shared_ptr<Entity>)>& func) override;
    void forEachEntity(const std::function<void(std::shared_ptr<const Entity>)>& func) const override;
    SharedEntityList getEntitiesInRadius(const MapNode& pos, int radius) const override;
    SharedMutableEntityList getMutableEntitiesInRadius(const MapNode& pos, int radius) override;
    SharedEntityList getEntitiesAt(const MapNode& pos) const override;
    SharedMutableEntityList getMutableEntitiesAt(const MapNode& pos) override;
    // End EntityContainer override

    void onAllEntitiesCreated();

    int getWidth() const;
    int getHeight() const;

    const std::vector<Tile>& getTiles() const
    {
        return tiles;
    }

    Tile getTile(int x, int y) const;

    bool isWilderness() const
    {
        return wilderness;
    }

    /**
     * Adds an Entity to the world immediately.
     *
     * Should not be called while iterating over Entities (use `requestAddEntity` instead).
     * If it is, an error is logged and the Entity is added later, as though `requestAddEntity` had been called.
     * Entities outside the map are ignored, and an error is logged.
     */
    void addEntity(std::shared_ptr<Entity> entity, int x, int y);

    /**
     * Adds an Entity to the world immediately.
     *
     * Should not be called while iterating over Entities (use `requestAddEntity` instead).
     * If it is, an error is logged and the Entity is added later, as though `requestAddEntity` had been called.
     * Entities outside the map are ignored, and an error is logged.
     */
    void addEntity(std::shared_ptr<Entity> entity, const MapNode& pos);

    /**
     * Schedules an Entity to be added to the world.
     *
     * The Entity will be added the next time `addPendingEntities` is called.
     */
    void requestAddEntity(std::shared_ptr<Entity> entity, int x, int y);

    /**
     * Schedules a local-only Entity (e.g. a UI effect) to be added to the world.
     *
     * Local Entities are given IDs from a separate range, so they do not affect the IDs of shared Entities in a net
     * game. They must not influence the game simulation.
     */
    void requestAddLocalEntity(std::shared_ptr<Entity> entity, int x, int y);

    /**
     * Adds all pending Entities to the world immediately.
     *
     * Should not be called while iterating over Entities.
     * If it is, an error is logged and nothing happens.
     */
    void addPendingEntities();

    /**
     * Removes an Entity from the world immediately.
     *
     * Should not be called while iterating over Entities; mark Entities for deletion instead.
     * If it is, an error is logged and nothing happens.
     */
    void removeEntity(std::shared_ptr<Entity> entity);

    /**
     * Gets a list of all entities currently present in the world (mutable version).
     *
     * Where possible, forEachMutableEntity should be used instead to avoid making a copy of this list.
     */
    SharedMutableEntityList getMutableEntities() const;

    /**
     * Gets a list of all entities currently present in the world (read-only version).
     *
     * Where possible, forEachEntity should be used instead to avoid making a copy of this list.
     */
    SharedEntityList getEntities() const;

    /**
     * Gets a raw pointer to the Entity with the given key (mutable version).
     *
     * This is not safe for long-term storage; the weak/shared pointer versions should be used instead.
     *
     * Returns nullptr if the Entity is not found.
     */
    Entity* getMutableEntity(int id) const;

    /**
     * Read-only version of `getMutableEntity`.
     */
    const Entity* getEntity(int id) const;

    /**
     * Gets a shared pointer to the Entity with the given key (mutable version).
     *
     * The weak pointer version should generally be preferred to avoid memory leaks, unless the Entity explicitly
     * needs to be kept alive even when it is removed from the level, e.g. for transported units or saving troops.
     *
     * Returns an empty shared_ptr if the Entity is not found.
     */
    std::shared_ptr<Entity> getMutableEntityShared(int id) const;

    /**
     * Read-only version of `getMutableEntityShared`.
     */
    std::shared_ptr<const Entity> getEntityShared(int id) const;

    /**
     * Gets a weak pointer to the Entity with the given key (mutable version).
     *
     * Returns an empty weak_ptr if the Entity is not found.
     */
    std::weak_ptr<Entity> getMutableEntityWeak(int id) const;

    /**
     * Read-only version of `getMutableEntityWeak`.
     */
    std::weak_ptr<const Entity> getEntityWeak(int id) const;

    /** This should be called whenever an Entity moves, to update the spatial index and notify nearby listeners. */
    void onEntityMoved(int entityId, const MapNode& newPos);

    /** See `SpatialIndex::addProximityListener`. */
    void addProximityListener(std::weak_ptr<ProximityListener> listener, const MapNode& pos, int radius);

    /** See `SpatialIndex::removeProximityListener`. */
    void removeProximityListener(std::weak_ptr<ProximityListener> listener);

    PassabilityMap* getPassabilityMap()
    {
        return &passabilityMap;
    }

    const PassabilityMap* getPassabilityMap() const
    {
        return &passabilityMap;
    }

    ResourceMap& getMutableResourceMap()
    {
        return resourceMap;
    }

    const ResourceMap& getResourceMap() const
    {
        return resourceMap;
    }

    /** Determines if two Entities are hostile towards each other.
     * Monsters are enemies of every player, but not of each other. Entities with no owner (other than monsters) have no
     * enemies. */
    bool areEnemies(const Entity& a, const Entity& b) const;

    /** Gets the fog of war of the given player (mutable version). */
    FogOfWar& getMutableFogOfWar(int playerId)
    {
        return fogOfWar.at(playerId);
    }

    /** Gets the fog of war of the given player (read-only version). */
    const FogOfWar& getFogOfWar(int playerId) const
    {
        return fogOfWar.at(playerId);
    }

private:
    void addEntityInternal(std::shared_ptr<Entity> entity, const MapNode& pos, bool isLocal);

    SharedEntityList getEntitiesFromIds(const std::vector<int>& entityIds) const;
    SharedMutableEntityList getMutableEntitiesFromIds(const std::vector<int>& entityIds) const;

    std::vector<TilePassability> createPassability(int width, int height) const;

    /** Adds a resource for every resource tile (gold and cropland). */
    void initializeTileResources();

    /** Gets the team an Entity belongs to, or `noTeam` if it does not take part in combat. */
    int getTeam(const Entity& entity) const;

    /** Whether we are currently iterating over the Entity list.
     * While this is true, the Entity list must not be modified. */
    bool isIteratingEntities() const
    {
        return entityIterationDepth > 0;
    }

private:
    static constexpr int noTeam = -1;
    static constexpr int monsterTeam = PlayerStore::maxPlayers;

    /** First ID given to local Entities; shared Entities should never reach this. */
    static constexpr int firstLocalId = 1 << 30;

    /** Number of active iterations over the Entity list (iterations may be nested).
     * Mutable so that iteration can be tracked in const methods. */
    mutable int entityIterationDepth = 0;

    std::vector<Tile> tiles;
    PassabilityMap passabilityMap;
    ResourceMap resourceMap;
    bool wilderness;

    /** Fog of war of each player, indexed by player ID. */
    std::vector<FogOfWar> fogOfWar;

    int nextId;
    int nextLocalId = firstLocalId;
    std::vector<PendingEntity> pendingEntities;
    std::unordered_map<int, std::shared_ptr<Entity>> entitiesById;
    std::vector<std::shared_ptr<Entity>> entitiesList;

    SpatialIndex spatialIndex;
};

}  // namespace Rival
