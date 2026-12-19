#pragma once

#include <string>

#include "audio/Sounds.h"
#include "entity/components/EntityComponent.h"

namespace Rival {

class AudioStore;
class AudioSystem;

/**
 * Abstract component that allows an entity to play voice clips.
 */
class VoiceComponent : public EntityComponent
{
protected:
    VoiceComponent(const AudioStore& audioStore, AudioSystem& audioSystem);

    /** Plays a random sound from the given SoundBank, which may be null. */
    void playRandomSound(const SoundBank* soundBank, const SoundConfig& soundCfg = {}) const;

public:
    static const std::string key;

protected:
    AudioSystem& audioSystem;

private:
    const AudioStore& audioStore;
};

}  // namespace Rival
