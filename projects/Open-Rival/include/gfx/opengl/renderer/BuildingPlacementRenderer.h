#pragma once

#include <memory>
#include <string>

#include "game/BuildingType.h"
#include "game/MapUtils.h"
#include "gfx/opengl/renderable/AtlasRenderable.h"
#include "gfx/opengl/renderable/SpriteRenderable.h"

namespace Rival {

class PathfindingMap;
class PlayerStore;
class Resources;
class Texture;
struct PlayerContext;

/**
 * Class responsible for rendering the building being placed by the local player.
 */
class BuildingPlacementRenderer
{
public:
    BuildingPlacementRenderer(const Resources& res, const PlayerContext& playerContext, const PlayerStore& playerStore);

    // Prevent copying
    BuildingPlacementRenderer(const BuildingPlacementRenderer&) = delete;
    BuildingPlacementRenderer& operator=(const BuildingPlacementRenderer&) = delete;

    /** Renders the building being placed, if any.
     * This expects the indexed texture shader to be in use. */
    void render(const PathfindingMap& map);

private:
    int getTxIndex(BuildingType buildingType) const;
    void renderBuilding(BuildingType buildingType, const MapNode& pos);
    void renderIndicators(BuildingType buildingType, const MapNode& pos, const PathfindingMap& map);

private:
    /** Maximum number of indicators (one for each corner of the building). */
    static constexpr int maxIndicators = 4;

    const Resources& res;
    const PlayerContext& playerContext;
    const PlayerStore& playerStore;

    std::shared_ptr<const Texture> paletteTexture;

    /** Created on demand, since it depends on the building type. */
    std::unique_ptr<SpriteRenderable> buildingRenderable;

    AtlasRenderable indicatorRenderable;
};

}  // namespace Rival
