#include "entity/components/VoiceComponent.h"

#include "audio/AudioSystem.h"

namespace Rival {

const std::string VoiceComponent::key = "voice";

VoiceComponent::VoiceComponent(const AudioStore& audioStore, AudioSystem& audioSystem)
    : EntityComponent(key)
    , audioSystem(audioSystem)
    , audioStore(audioStore)
{
}

void VoiceComponent::playRandomSound(const SoundBank* soundBank, const SoundConfig& soundCfg) const
{
    if (!soundBank)
    {
        return;
    }

    audioSystem.playSound(audioStore, soundBank->getRandomSound(), soundCfg);
}

}  // namespace Rival
