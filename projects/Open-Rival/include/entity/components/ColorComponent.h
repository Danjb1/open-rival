#pragma once

#include <memory>
#include <string>

#include "entity/components/EntityComponent.h"

namespace Rival {

class RestComponent;

/**
 * Component that determines which palette an Entity should be rendered with.
 *
 * Entities normally use their team's palette, but flash a different colour while selected or resting.
 */
class ColorComponent : public EntityComponent
{
public:
    ColorComponent(int defaultPaletteIndex);

    // Begin EntityComponent override
    void onEntityFirstAddedToWorld(World* world) override;
    void update(int delta) override;
    // End EntityComponent override

    /** Gets the palette index to use for rendering. Selection is passed in because it is local player state. */
    int getPaletteIndex(bool isSelected) const;

public:
    static const std::string key;

    /** Duration of each "on" or "off" phase of a flash. */
    static constexpr int flashIntervalMs = 250;

private:
    bool isFlashOn() const;

private:
    std::weak_ptr<RestComponent> weakRestComp;

    int defaultPaletteIndex;

    int flashTimeElapsed = 0;
};

}  // namespace Rival
