#pragma once

#include <memory>

#include "entity/components/InteractionComponent.h"

namespace Rival {

class AttackComponent;
class MovementComponent;
class UnitVoiceComponent;

/**
 * InteractionComponent for units, which can be ordered to move and attack.
 */
class UnitInteractionComponent : public InteractionComponent
{
public:
    using InteractionComponent::InteractionComponent;

    // Begin EntityComponent override
    void onEntityFirstAddedToWorld(World* world) override;
    // End EntityComponent override

    // Begin InteractionComponent override
    void onSelected(const PlayerStore& playerStore, bool isLeader) override;
    bool onTileClicked(GameCommandInvoker& cmdInvoker,
            const PlayerStore& playerStore,
            const PlayerContext& playerContext) override;
    // End InteractionComponent override

private:
    bool attackTile(GameCommandInvoker& cmdInvoker, const PlayerContext& playerContext);
    bool moveToTile(GameCommandInvoker& cmdInvoker, const PlayerContext& playerContext);
    void spawnIssueCommandEffectUnderMouse(const PlayerContext& playerContext) const;

private:
    std::weak_ptr<MovementComponent> weakMovementComponent;
    std::weak_ptr<AttackComponent> weakAttackComponent;
    std::weak_ptr<UnitVoiceComponent> weakVoiceComponent;
};

}  // namespace Rival
