#pragma once

namespace Rival {

/**
 * Interface used to listen to entities appearing or moving within a radius of some position.
 */
class ProximityListener
{
public:
    /** Called when an entity is added to the world, or moves to a new tile, within the listener's radius.
     * This may be the listener's own entity. */
    virtual void onProximityEvent(int entityId) = 0;
};

}  // namespace Rival
