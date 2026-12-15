#pragma once

#include "entity/components/InteractionComponent.h"

namespace Rival {

/**
 * InteractionComponent for buildings.
 */
class BuildingInteractionComponent : public InteractionComponent
{
public:
    using InteractionComponent::InteractionComponent;

    // Begin InteractionComponent override
    void onSelected(const PlayerStore& playerStore, bool isLeader) override;
    bool onTileClicked(GameCommandInvoker& cmdInvoker,
            const PlayerStore& playerStore,
            const PlayerContext& playerContext) override;
    // End InteractionComponent override
};

}  // namespace Rival
