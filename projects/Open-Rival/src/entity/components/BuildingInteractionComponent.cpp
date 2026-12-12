#include "entity/components/BuildingInteractionComponent.h"

#include "entity/components/VoiceComponent.h"

namespace Rival {

void BuildingInteractionComponent::onSelected(const PlayerStore& playerStore, bool /*isLeader*/)
{
    if (isEnemy(playerStore))
    {
        // Do nothing when an enemy building is selected
        return;
    }

    // TODO: Buildings don't have a VoiceComponent yet
    if (const auto voiceComponent = weakVoiceComponent.lock())
    {
        voiceComponent->playSound(UnitSoundType::Select);
    }
}

bool BuildingInteractionComponent::onTileClicked(
        GameCommandInvoker& /*cmdInvoker*/, const PlayerStore& /*playerStore*/, const PlayerContext& /*playerContext*/)
{
    // Buildings can't be given orders
    return false;
}

}  // namespace Rival
