#pragma once

#include <memory>
#include <string>

#include "commands/GameCommand.h"
#include "entity/components/EntityComponent.h"
#include "game/PlayerState.h"

namespace Rival {

class OwnerComponent;
class VoiceComponent;
struct PlayerContext;

/**
 * Abstract component that determines how an Entity responds to being selected, targeted, or given orders by the player.
 */
class InteractionComponent : public EntityComponent
{
public:
    InteractionComponent();

    // Begin EntityComponent override
    virtual void onEntityFirstAddedToWorld(World* world) override;
    // End EntityComponent override

    /**
     * Determines if this Entity can be selected.
     */
    bool isSelectable() const;

    /**
     * Called when this Entity is selected.
     *
     * This could be called as a result of the entity being clicked directly, or a drag-select. In the case of a
     * drag-select, isLeader will be true for only 1 unit.
     */
    virtual void onSelected(const PlayerStore& playerStore, bool isLeader) = 0;

    /**
     * Called when this Entity is targeted by an action.
     */
    void onTargeted(GameCommandInvoker& cmdInvoker, const PlayerStore& playerStore, const PlayerContext& playerContext);

    /**
     * Called when a tile is clicked, with this Entity selected.
     *
     * If a group is selected, this is only called for the group leader.
     */
    virtual bool onTileClicked(
            GameCommandInvoker& cmdInvoker, const PlayerStore& playerStore, const PlayerContext& playerContext) = 0;

protected:
    /** Determines if this Entity belongs to an enemy of the local player. */
    bool isEnemy(const PlayerStore& playerStore) const;

private:
    bool isEntityTargetableBySelection(const PlayerContext& playerContext) const;

public:
    static const std::string key;

protected:
    std::weak_ptr<OwnerComponent> weakOwnerComponent;
    std::weak_ptr<VoiceComponent> weakVoiceComponent;
};

}  // namespace Rival
