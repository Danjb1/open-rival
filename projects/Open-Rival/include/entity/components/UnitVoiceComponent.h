#pragma once

#include <memory>

#include "audio/Sounds.h"
#include "entity/Unit.h"
#include "entity/components/HealthComponent.h"
#include "entity/components/VoiceComponent.h"
#include "game/UnitType.h"

namespace Rival {

class UnitDef;

/**
 * Component that allows a unit to play voice clips.
 */
class UnitVoiceComponent
    : public VoiceComponent
    , public UnitStateListener
{

public:
    UnitVoiceComponent(const AudioStore& audioStore, AudioSystem& audioSystem, const UnitDef& unitDef);

    // Begin EntityComponent override
    void onEntityFirstAddedToWorld(World* world) override;
    void destroy() override;
    // End EntityComponent override

    // Begin UnitStateListener override
    void onUnitStateChanged(Unit* unit, const UnitState newState) override;
    // Begin UnitStateListener override

    void playSound(UnitSoundType soundType);

private:
    bool isUnitTypeAlreadySpeaking(UnitType unitType) const;
    void playDeathSound();

private:
    const UnitDef& unitDef;
};

}  // namespace Rival
