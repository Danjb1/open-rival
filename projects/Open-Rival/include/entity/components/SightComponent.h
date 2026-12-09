#pragma once

#include <deque>
#include <string>

#include "entity/components/EntityComponent.h"
#include "game/MapUtils.h"

namespace Rival {

class FogOfWar;

/**
 * Component that reveals the fog of war around an Entity, for the player that owns it.
 *
 * When the Entity moves, the fog returns to the tiles it can no longer see after a short delay.
 * When the Entity is removed from the world, the fog returns immediately.
 */
class SightComponent : public EntityComponent
{
public:
    SightComponent(int radius);

    // Begin EntityComponent override
    void onEntityAddedToWorld(World* world) override;
    void onEntityRemovedFromWorld(World* world) override;
    void onEntityMoved() override;
    void update(int delta) override;
    // End EntityComponent override

public:
    static const std::string key;

    /** Time before the fog returns to tiles that are no longer in sight. */
    static constexpr int fogReturnDelayMs = 1000;

private:
    /** Sight that was added at a previous position, and is due to be removed. */
    struct PendingRemoval
    {
        MapNode pos;
        int timeRemainingMs;
    };

private:
    int radius;

    /** Fog of war to which sight is currently added, if any. */
    FogOfWar* fog = nullptr;

    /** Position at which sight was most recently added. */
    MapNode sightPos = MapNode::Invalid;

    /** Ordered by time remaining, since every removal has the same delay. */
    std::deque<PendingRemoval> pendingRemovals;
};

}  // namespace Rival
