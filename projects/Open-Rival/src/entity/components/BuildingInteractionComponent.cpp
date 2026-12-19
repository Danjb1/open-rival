#include "entity/components/BuildingInteractionComponent.h"

#include "entity/Entity.h"
#include "entity/components/BuildingVoiceComponent.h"

namespace Rival {

void BuildingInteractionComponent::onEntityFirstAddedToWorld(World* world)
{
    InteractionComponent::onEntityFirstAddedToWorld(world);

    weakVoiceComponent = entity->getComponentWeak<BuildingVoiceComponent>(BuildingVoiceComponent::key);
}

void BuildingInteractionComponent::onSelected(const PlayerStore& playerStore, bool /*isLeader*/)
{
    if (isEnemy(playerStore))
    {
        // Do nothing when an enemy building is selected
        return;
    }

    if (const auto voiceComponent = weakVoiceComponent.lock())
    {
        voiceComponent->playSound(BuildingSoundType::Select);
    }
}

bool BuildingInteractionComponent::onTileClicked(
        GameCommandInvoker& /*cmdInvoker*/, const PlayerStore& /*playerStore*/, const PlayerContext& /*playerContext*/)
{
    // Buildings can't be given orders
    return false;
}

}  // namespace Rival
