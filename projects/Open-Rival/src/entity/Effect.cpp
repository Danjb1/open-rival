#include "entity/Effect.h"

#include "gfx/RenderUtils.h"

namespace Rival {

std::string Effect::getName() const
{
    // This is never displayed in-game
    return getDebugName();
}

std::string Effect::getDebugName() const
{
    return "[Effect] " + effectDef.texture + " (" + std::to_string(id) + ")";
}

void Effect::addListener(std::weak_ptr<EffectListener> listener)
{
    if (listener.expired())
    {
        return;
    }
    listeners.emplace(listener);
}

void Effect::removeListener(std::weak_ptr<EffectListener> listener)
{
    if (listener.expired())
    {
        return;
    }
    listeners.erase(listener);
}

void Effect::onAnimationFinished()
{
    CollectionUtils::forEachWeakPtr<EffectListener>(
            listeners, [&](auto listener) { listener->onEffectFinished(this); });
    markForDeletion();
}

float Effect::getZOffset() const
{
    // Overlay effects should be rendered on top of other entities!
    return effectDef.layer == EffectDef::Layer::Overlay ? RenderUtils::zOffsetEffects : 0.f;
}

}  // namespace Rival
