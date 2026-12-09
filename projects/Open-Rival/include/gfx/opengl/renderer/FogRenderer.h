#pragma once

#include <cstdint>
#include <memory>
#include <vector>

#include "game/MapUtils.h"
#include "gfx/RenderConstants.h"
#include "gfx/opengl/renderable/SpriteRenderable.h"

namespace Rival {

class Camera;
class FogOfWar;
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
    /** Combines the fog of all team members into `fogGrid`, covering the given (inclusive) tile range. */
    void buildFogGrid(const std::vector<const FogOfWar*>& teamFog, int minX, int minY, int maxX, int maxY);

    /** Gets the flags of a tile from `fogGrid`. Tiles outside the map are never clear. */
    std::uint8_t getFogFlags(const MapNode& node) const;

    /** Gets the sprite index (within a layer) to use for a hidden tile, based on which of its corners are clear. */
    int getSpriteIndex(const MapNode& node, std::uint8_t clearFlag) const;

private:
    // The maximum number of tiles we can render at once, for each layer
    static constexpr int maxTilesToRender = RenderUtils::maxTilesX * RenderUtils::maxTilesY;

    // Each layer contains a sprite for every combination of clear corners, except "all clear"
    static constexpr int numSpritesPerLayer = 15;

    static constexpr std::uint8_t visibleFlag = 1 << 0;
    static constexpr std::uint8_t exploredFlag = 1 << 1;

    std::shared_ptr<const Texture> paletteTexture;
    const PlayerStore& playerStore;
    SpriteRenderable renderable;

    // Per-frame data, kept between frames to avoid reallocating it
    std::vector<std::uint8_t> fogGrid;
    int fogGridMinX = 0;
    int fogGridMinY = 0;
    int fogGridWidth = 0;
    int fogGridHeight = 0;
    std::vector<SpriteImage> fogSprites;
    std::vector<SpriteImage> blackSprites;
};

}  // namespace Rival
