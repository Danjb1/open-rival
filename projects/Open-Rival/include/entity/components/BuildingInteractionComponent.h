#pragma once

#include <memory>

#include "entity/components/InteractionComponent.h"

namespace Rival {

class BuildingVoiceComponent;

/**
 * InteractionComponent for buildings.
 */
class BuildingInteractionComponent : public InteractionComponent
{
public:
    using InteractionComponent::InteractionComponent;

    // Begin EntityComponent override
    void onEntityFirstAddedToWorld(World* world) override;
    // End EntityComponent override

    // Begin InteractionComponent override
    void onSelected(const PlayerStore& playerStore, bool isLeader) override;
    bool onTileClicked(GameCommandInvoker& cmdInvoker,
            const PlayerStore& playerStore,
            const PlayerContext& playerContext) override;
    // End InteractionComponent override

private:
    std::weak_ptr<BuildingVoiceComponent> weakVoiceComponent;
};

}  // namespace Rival
