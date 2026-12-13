#include "entity/components/ColorComponent.h"

#include "entity/Entity.h"
#include "entity/components/RestComponent.h"
#include "gfx/PaletteUtils.h"

namespace Rival {

const std::string ColorComponent::key = "color";

ColorComponent::ColorComponent(int defaultPaletteIndex)
    : EntityComponent(key)
    , defaultPaletteIndex(defaultPaletteIndex)
{
}

void ColorComponent::onEntityFirstAddedToWorld(World*)
{
    weakRestComp = entity->getComponentWeak<RestComponent>(RestComponent::key);
}

void ColorComponent::update(int delta)
{
    flashTimeElapsed = (flashTimeElapsed + delta) % (2 * flashIntervalMs);
}

int ColorComponent::getPaletteIndex(bool isSelected) const
{
    if (!isFlashOn())
    {
        return defaultPaletteIndex;
    }

    if (isSelected)
    {
        return PaletteUtils::paletteIndexSelected;
    }

    const auto restComp = weakRestComp.lock();
    if (restComp && restComp->isResting())
    {
        return PaletteUtils::paletteIndexResting;
    }

    return defaultPaletteIndex;
}

bool ColorComponent::isFlashOn() const
{
    return flashTimeElapsed < flashIntervalMs;
}

}  // namespace Rival
