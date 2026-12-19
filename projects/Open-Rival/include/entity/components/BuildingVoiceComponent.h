#pragma once

#include "audio/Sounds.h"
#include "entity/components/VoiceComponent.h"

namespace Rival {

class BuildingDef;

/**
 * Component that allows a building to play voice clips.
 */
class BuildingVoiceComponent : public VoiceComponent
{
public:
    BuildingVoiceComponent(const AudioStore& audioStore, AudioSystem& audioSystem, const BuildingDef& buildingDef);

    void playSound(BuildingSoundType soundType);

private:
    const BuildingDef& buildingDef;
};

}  // namespace Rival
