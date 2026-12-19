#include "entity/components/BuildingVoiceComponent.h"

#include "game/BuildingDef.h"

namespace Rival {

BuildingVoiceComponent::BuildingVoiceComponent(
        const AudioStore& audioStore, AudioSystem& audioSystem, const BuildingDef& buildingDef)
    : VoiceComponent(audioStore, audioSystem)
    , buildingDef(buildingDef)
{
}

void BuildingVoiceComponent::playSound(BuildingSoundType soundType)
{
    playRandomSound(buildingDef.getSoundBank(soundType));
}

}  // namespace Rival
