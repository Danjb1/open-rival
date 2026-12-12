#include "entity/components/InteractionComponent.h"

#include <memory>
#include <vector>

#include "commands/AttackCommand.h"
#include "entity/Entity.h"
#include "entity/components/AttackComponent.h"
#include "entity/components/OwnerComponent.h"
#include "entity/components/VoiceComponent.h"
#include "game/PlayerContext.h"

namespace Rival {

const std::string InteractionComponent::key = "interaction";

InteractionComponent::InteractionComponent()
    : EntityComponent(key)
{
}

void InteractionComponent::onEntityFirstAddedToWorld(World*)
{
    weakOwnerComponent = entity->getComponentWeak<OwnerComponent>(OwnerComponent::key);
    weakVoiceComponent = entity->getComponentWeak<VoiceComponent>(VoiceComponent::key);
}

bool InteractionComponent::isSelectable() const
{
    // TODO: return false for walls, etc.
    return true;
}

void InteractionComponent::onTargeted(
        GameCommandInvoker& cmdInvoker, const PlayerStore& playerStore, const PlayerContext& playerContext)
{
    PlayerAction actionToPerform = playerContext.getCurrentAction();

    if (actionToPerform == PlayerAction::None)
    {
        // No explicit action, but it can be inferred from the context
        if (isEnemy(playerStore))
        {
            actionToPerform = PlayerAction::Attack;
        }
    }

    if (actionToPerform == PlayerAction::Attack)
    {
        /*
         * This is a little complicated.
         * Whether or not we play a voice clip here depends on the leader of the selection.
         * BUT, we need to issue an AttackCommand either way, because other entities in the selection might still be
         * able to attack us.
         */

        if (isEntityTargetableBySelection(playerContext))
        {
            // Play a sound (from a currently-selected unit)
            std::shared_ptr<Entity> selectedEntity = playerContext.getFirstSelectedEntity().lock();
            if (const auto voiceComponent = selectedEntity->getComponent<VoiceComponent>())
            {
                voiceComponent->playSound(UnitSoundType::Move);
            }
        }

        // Issue an AttackCommand
        std::vector<int> entityIds = playerContext.getSelectedEntityIdsVector();
        cmdInvoker.dispatchCommand(std::make_shared<AttackCommand>(entityIds, entity->getId()));
    }
}

bool InteractionComponent::isEnemy(const PlayerStore& playerStore) const
{
    const auto ownerComponent = weakOwnerComponent.lock();
    return ownerComponent && !playerStore.isSameTeam(ownerComponent->getPlayerId());
}

bool InteractionComponent::isEntityTargetableBySelection(const PlayerContext& playerContext) const
{
    std::shared_ptr<Entity> selectedEntity = playerContext.getFirstSelectedEntity().lock();
    if (const auto attackComponent = selectedEntity->getComponent<AttackComponent>())
    {
        return attackComponent->isValidTarget(entity->shared_from_this());
    }

    return false;
}

}  // namespace Rival
