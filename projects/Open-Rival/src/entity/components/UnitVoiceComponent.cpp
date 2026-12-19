#include "entity/components/UnitVoiceComponent.h"

#include "audio/AudioSystem.h"
#include "entity/Entity.h"
#include "entity/Unit.h"
#include "game/UnitDef.h"

namespace Rival {

UnitVoiceComponent::UnitVoiceComponent(const AudioStore& audioStore, AudioSystem& audioSystem, const UnitDef& unitDef)
    : VoiceComponent(audioStore, audioSystem)
    , unitDef(unitDef)
{
}

void UnitVoiceComponent::onEntityFirstAddedToWorld(World*)
{
    if (Unit* unit = entity->as<Unit>())
    {
        unit->addStateListener(std::dynamic_pointer_cast<UnitStateListener>(shared_from_this()));
    }
}

void UnitVoiceComponent::destroy()
{
    if (Unit* unit = entity->as<Unit>())
    {
        unit->removeStateListener(std::dynamic_pointer_cast<UnitStateListener>(shared_from_this()));
    }
}

void UnitVoiceComponent::playSound(UnitSoundType soundType)
{
    Unit* unit = entity->as<Unit>();
    if (!unit)
    {
        return;
    }

    if (isUnitTypeAlreadySpeaking(unit->getUnitType()))
    {
        return;
    }

    SoundConfig soundCfg;
    soundCfg.unitType = unit->getUnitType();
    playRandomSound(unitDef.getSoundBank(soundType), soundCfg);
}

bool UnitVoiceComponent::isUnitTypeAlreadySpeaking(UnitType unitType) const
{
    // There can only be 1 voice clip playing at a time, per unit type
    std::unordered_map<SoundSourceId, SoundSource> playedSounds = audioSystem.getPlayedSounds();

    for (const auto& playedSound : playedSounds)
    {
        const SoundSource& source = playedSound.second;
        if (source.cfg.unitType != unitType)
        {
            continue;
        }

        SoundSourceId sourceId = playedSound.first;
        if (audioSystem.isSoundPlaying(sourceId))
        {
            return true;
        }
    }

    return false;
}

void UnitVoiceComponent::onUnitStateChanged(Unit*, const UnitState newState)
{
    if (newState == UnitState::Dying)
    {
        playDeathSound();
    }
}

void UnitVoiceComponent::playDeathSound()
{
    Unit* unit = entity->as<Unit>();
    if (!unit)
    {
        return;
    }

    SoundConfig soundCfg;
    soundCfg.unitType = unit->getUnitType();
    playRandomSound(unitDef.getSoundBank(UnitSoundType::Die), soundCfg);
}

}  // namespace Rival
