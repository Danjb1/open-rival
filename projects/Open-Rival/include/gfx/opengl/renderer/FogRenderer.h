#pragma once

#include <functional>
#include <memory>
#include <vector>

#include "game/MapUtils.h"
#include "gfx/RenderConstants.h"
#include "gfx/opengl/renderable/SpriteRenderable.h"

namespace Rival {

class Camera;
class PlayerStore;
class Spritesheet;
class Texture;
class World;

/**
 * Class responsible for rendering the fog of war of the local player's team.
 *
 * Renders the fog layer (tiles out of sight) and, on top of it, the black layer (unexplored tiles).
 * Depth testing should be disabled, since these layers are drawn on top of everything in the world.
 */
class FogRenderer
{
public:
    FogRenderer(std::shared_ptr<const Spritesheet> spritesheet,
            std::shared_ptr<const Texture> paletteTexture,
            const PlayerStore& playerStore);

    void render(const Camera& camera, const World& world, bool blackLayerEnabled, bool fogLayerEnabled);

private:
    using TilePredicate = std::function<bool(const MapNode&)>;

    /** Gets the sprite index (within a layer) to use for a hidden tile, based on which of its corners are clear. */
    static int getSpriteIndex(const MapNode& node, const MapBounds& area, const TilePredicate& isClear);

private:
    // The maximum number of tiles we can render at once, for each layer
    static constexpr int maxTilesToRender = RenderUtils::maxTilesX * RenderUtils::maxTilesY;

    // Each layer contains a sprite for every combination of clear corners, except "all clear"
    static constexpr int numSpritesPerLayer = 15;

    std::shared_ptr<const Texture> paletteTexture;
    const PlayerStore& playerStore;
    SpriteRenderable renderable;
};

}  // namespace Rival
