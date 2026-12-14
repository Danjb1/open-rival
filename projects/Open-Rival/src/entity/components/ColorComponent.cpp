#include "entity/components/ColorComponent.h"

#include "entity/Entity.h"
#include "entity/components/RestComponent.h"
#include "gfx/PaletteUtils.h"

namespace Rival {

const std::string ColorComponent::key = "color";

ColorComponent::ColorComponent(int defaultTeamColorsIndex)
    : EntityComponent(key)
    , defaultTeamColorsIndex(defaultTeamColorsIndex)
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

int ColorComponent::getTeamColorsIndex(bool isSelected) const
{
    if (!isFlashOn())
    {
        return defaultTeamColorsIndex;
    }

    if (isSelected)
    {
        return PaletteUtils::teamColorsIndexSelected;
    }

    const auto restComp = weakRestComp.lock();
    if (restComp && restComp->isResting())
    {
        return PaletteUtils::teamColorsIndexResting;
    }

    return defaultTeamColorsIndex;
}

bool ColorComponent::isFlashOn() const
{
    return flashTimeElapsed < flashIntervalMs;
}

}  // namespace Rival
