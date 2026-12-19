#include "entity/components/UnitInteractionComponent.h"

#include <vector>

#include "commands/AttackCommand.h"
#include "commands/MoveCommand.h"
#include "entity/Entity.h"
#include "entity/components/AttackComponent.h"
#include "entity/components/MovementComponent.h"
#include "entity/components/OwnerComponent.h"
#include "entity/components/UnitVoiceComponent.h"
#include "game/PlayerContext.h"
#include "gfx/RenderUtils.h"

namespace Rival {

void UnitInteractionComponent::onEntityFirstAddedToWorld(World* world)
{
    InteractionComponent::onEntityFirstAddedToWorld(world);

    weakMovementComponent = entity->getComponentWeak<MovementComponent>(MovementComponent::key);
    weakAttackComponent = entity->getComponentWeak<AttackComponent>(AttackComponent::key);
    weakVoiceComponent = entity->getComponentWeak<UnitVoiceComponent>(UnitVoiceComponent::key);
}

void UnitInteractionComponent::onSelected(const PlayerStore& playerStore, bool isLeader)
{
    if (isEnemy(playerStore))
    {
        // Do nothing when an enemy unit is selected
        return;
    }

    // Leader should play a sound when selected
    if (isLeader)
    {
        const auto voiceComponent = weakVoiceComponent.lock();
        if (voiceComponent)
        {
            voiceComponent->playSound(UnitSoundType::Select);
        }
    }
}

bool UnitInteractionComponent::onTileClicked(
        GameCommandInvoker& cmdInvoker, const PlayerStore& playerStore, const PlayerContext& playerContext)
{
    // Check owner
    const auto ownerComponent = weakOwnerComponent.lock();
    if (!ownerComponent || !playerStore.isLocalPlayer(ownerComponent->getPlayerId()))
    {
        // Other players' units cannot be controlled
        return false;
    }

    PlayerAction currentAction = playerContext.getCurrentAction();

    // TODO: Handle other actions (e.g. harvest, cast spell)
    if (currentAction == PlayerAction::Attack)
    {
        return attackTile(cmdInvoker, playerContext);
    }

    return moveToTile(cmdInvoker, playerContext);
}

bool UnitInteractionComponent::attackTile(GameCommandInvoker& cmdInvoker, const PlayerContext& playerContext)
{
    // Command selected entities to attack
    if (auto attackComponent = weakAttackComponent.lock())
    {
        // Play a sound
        if (const auto voiceComponent = weakVoiceComponent.lock())
        {
            voiceComponent->playSound(UnitSoundType::Move);
        }

        // Issue the AttackCommand
        std::vector<int> entityIds = playerContext.getSelectedEntityIdsVector();
        cmdInvoker.dispatchCommand(std::make_shared<AttackCommand>(entityIds, playerContext.tileUnderMouse));
        spawnIssueCommandEffectUnderMouse(playerContext);
        return true;
    }

    return false;
}

bool UnitInteractionComponent::moveToTile(GameCommandInvoker& cmdInvoker, const PlayerContext& playerContext)
{
    // Command selected entities to move
    if (auto moveComponent = weakMovementComponent.lock())
    {
        // Play a sound
        if (const auto voiceComponent = weakVoiceComponent.lock())
        {
            voiceComponent->playSound(UnitSoundType::Move);
        }

        // Issue the MoveCommand
        std::vector<int> entityIds = playerContext.getSelectedEntityIdsVector();
        cmdInvoker.dispatchCommand(std::make_shared<MoveCommand>(entityIds, playerContext.tileUnderMouse));
        spawnIssueCommandEffectUnderMouse(playerContext);
        return true;
    }

    return false;
}

void UnitInteractionComponent::spawnIssueCommandEffectUnderMouse(const PlayerContext& playerContext) const
{
    // Place the effect precisely under the mouse
    const MapNode& tile = playerContext.tileUnderMouse;
    const glm::vec2 tileCentrePx = {
        static_cast<float>(RenderUtils::tileToPx_X(tile.x) + RenderUtils::tileWidthPx / 2),
        static_cast<float>(RenderUtils::tileToPx_Y(tile.x, tile.y) + RenderUtils::tileHeightPx / 2),
    };
    spawnIssueCommandEffect(tile, playerContext.mouseInWorldPx - tileCentrePx);
}

}  // namespace Rival
