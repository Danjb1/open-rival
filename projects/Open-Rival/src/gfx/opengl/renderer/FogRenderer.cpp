#include "gfx/opengl/renderer/FogRenderer.h"

#include <algorithm>  // std::max, std::min
#include <array>
#include <cmath>  // std::ceil

#include "game/FogOfWar.h"
#include "game/PlayerState.h"
#include "game/World.h"
#include "gfx/Camera.h"
#include "gfx/RenderUtils.h"
#include "gfx/Texture.h"
#include "gfx/opengl/Shaders.h"

namespace Rival {

namespace {

/** A corner of a tile, and the neighbors that share it. */
struct Corner
{
    int flag;
    std::array<Facing, 3> neighbors;
};

// The flag values match the order of sprites within each layer of the spritesheet
constexpr std::array<Corner, 4> corners = { {
        { 1, { Facing::West, Facing::NorthWest, Facing::SouthWest } },   // Left
        { 2, { Facing::South, Facing::SouthWest, Facing::SouthEast } },  // Bottom
        { 4, { Facing::East, Facing::NorthEast, Facing::SouthEast } },   // Right
        { 8, { Facing::North, Facing::NorthWest, Facing::NorthEast } },  // Top
} };

}  // namespace

FogRenderer::FogRenderer(std::shared_ptr<const Spritesheet> spritesheet,
        std::shared_ptr<const Texture> paletteTexture,
        const PlayerStore& playerStore)
    : paletteTexture(paletteTexture)
    , playerStore(playerStore)
    , renderable { spritesheet, 2 * maxTilesToRender }
{
}

void FogRenderer::render(const Camera& camera, const World& world, bool blackLayerEnabled, bool fogLayerEnabled)
{
    if (!blackLayerEnabled && !fogLayerEnabled)
    {
        return;
    }

    std::vector<const FogOfWar*> teamFog;
    for (int playerId = 0; playerId < PlayerStore::maxPlayers; ++playerId)
    {
        if (playerStore.isSameTeam(playerId))
        {
            teamFog.push_back(&world.getFogOfWar(playerId));
        }
    }

    if (teamFog.empty())
    {
        return;
    }

    // All players' fog shares the same map bounds
    const MapBounds& area = *teamFog.front();

    const TilePredicate isExplored = [&](const MapNode& node) {
        return std::any_of(teamFog.cbegin(), teamFog.cend(), [&](const FogOfWar* fog) { return fog->isExplored(node); });
    };
    const TilePredicate isVisible = [&](const MapNode& node) {
        return std::any_of(teamFog.cbegin(), teamFog.cend(), [&](const FogOfWar* fog) { return fog->isVisible(node); });
    };

    // Find the visible tiles, including those partially visible at the edges of the screen
    const int minX = std::max(static_cast<int>(camera.getLeft()) - 1, 0);
    const int minY = std::max(static_cast<int>(camera.getTop()) - 1, 0);
    const int maxX = std::min(minX + static_cast<int>(std::ceil(camera.getWidth())) + 3, world.getWidth() - 1);
    const int maxY = std::min(minY + static_cast<int>(std::ceil(camera.getHeight())) + 3, world.getHeight() - 1);

    std::vector<SpriteImage> fogSprites;
    std::vector<SpriteImage> blackSprites;
    const glm::vec2 size = { static_cast<float>(RenderUtils::tileSpriteWidthPx),
        static_cast<float>(RenderUtils::tileSpriteHeightPx) };

    for (int y = minY; y <= maxY; ++y)
    {
        for (int x = minX; x <= maxX; ++x)
        {
            const MapNode node = { x, y };
            const glm::vec2 position = { static_cast<float>(RenderUtils::tileToPx_X(x)),
                static_cast<float>(RenderUtils::tileToPx_Y(x, y)) };

            if (fogLayerEnabled && !isVisible(node))
            {
                const int spriteIndex = getSpriteIndex(node, area, isVisible);
                if (spriteIndex < numSpritesPerLayer)
                {
                    fogSprites.push_back({ position, size, numSpritesPerLayer + spriteIndex });
                }
            }

            if (blackLayerEnabled && !isExplored(node))
            {
                const int spriteIndex = getSpriteIndex(node, area, isExplored);
                if (spriteIndex < numSpritesPerLayer)
                {
                    blackSprites.push_back({ position, size, spriteIndex });
                }
            }
        }
    }

    // The black layer is drawn on top of the fog layer
    fogSprites.insert(fogSprites.end(), blackSprites.cbegin(), blackSprites.cend());
    renderable.setSprites(fogSprites);

    // Use the default palette
    glUniform1f(Shaders::worldShader.paletteTxYUnitUniformLoc, 0);
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, paletteTexture->getId());

    renderable.draw();
}

int FogRenderer::getSpriteIndex(const MapNode& node, const MapBounds& area, const TilePredicate& isClear)
{
    // A corner is clear if any of the tiles that share it is clear
    int spriteIndex = 0;

    for (const Corner& corner : corners)
    {
        const bool isCornerClear = std::any_of(corner.neighbors.cbegin(), corner.neighbors.cend(), [&](Facing dir) {
            const std::optional<MapNode> neighbor = MapUtils::getNeighbor(node, dir, area);
            return neighbor && isClear(*neighbor);
        });

        if (isCornerClear)
        {
            spriteIndex |= corner.flag;
        }
    }

    return spriteIndex;
}

}  // namespace Rival
