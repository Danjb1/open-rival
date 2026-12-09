#include "gfx/opengl/renderer/FogRenderer.h"

#include <algorithm>  // std::max, std::min
#include <array>
#include <cmath>  // std::ceil
#include <cstdint>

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

    // Find the visible tiles, including those partially visible at the edges of the screen
    const int minX = std::max(static_cast<int>(camera.getLeft()) - 1, 0);
    const int minY = std::max(static_cast<int>(camera.getTop()) - 1, 0);
    const int maxX = std::min(minX + static_cast<int>(std::ceil(camera.getWidth())) + 3, world.getWidth() - 1);
    const int maxY = std::min(minY + static_cast<int>(std::ceil(camera.getHeight())) + 3, world.getHeight() - 1);

    // Include a margin so that the neighbors of every rendered tile are in the grid
    buildFogGrid(teamFog,
            minX - MapUtils::eastWestTileSpan,
            minY - 1,
            maxX + MapUtils::eastWestTileSpan,
            maxY + 1);

    fogSprites.clear();
    blackSprites.clear();
    const glm::vec2 size = { static_cast<float>(RenderUtils::tileSpriteWidthPx),
        static_cast<float>(RenderUtils::tileSpriteHeightPx) };

    for (int y = minY; y <= maxY; ++y)
    {
        for (int x = minX; x <= maxX; ++x)
        {
            const MapNode node = { x, y };
            const std::uint8_t flags = getFogFlags(node);
            const glm::vec2 position = { static_cast<float>(RenderUtils::tileToPx_X(x)),
                static_cast<float>(RenderUtils::tileToPx_Y(x, y)) };

            if (fogLayerEnabled && !(flags & visibleFlag))
            {
                const int spriteIndex = getSpriteIndex(node, visibleFlag);
                if (spriteIndex < numSpritesPerLayer)
                {
                    fogSprites.push_back({ position, size, numSpritesPerLayer + spriteIndex });
                }
            }

            if (blackLayerEnabled && !(flags & exploredFlag))
            {
                const int spriteIndex = getSpriteIndex(node, exploredFlag);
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

void FogRenderer::buildFogGrid(const std::vector<const FogOfWar*>& teamFog, int minX, int minY, int maxX, int maxY)
{
    fogGridMinX = minX;
    fogGridMinY = minY;
    fogGridWidth = maxX - minX + 1;
    fogGridHeight = maxY - minY + 1;
    fogGrid.assign(fogGridWidth * fogGridHeight, 0);

    // All players' fog shares the same map bounds
    const MapBounds& area = *teamFog.front();

    // Tiles outside the map keep no flags
    const int startX = std::max(minX, 0);
    const int startY = std::max(minY, 0);
    const int endX = std::min(maxX, area.getWidth() - 1);
    const int endY = std::min(maxY, area.getHeight() - 1);

    for (int y = startY; y <= endY; ++y)
    {
        for (int x = startX; x <= endX; ++x)
        {
            const MapNode node = { x, y };
            std::uint8_t flags = 0;
            for (const FogOfWar* fog : teamFog)
            {
                if (fog->isVisible(node))
                {
                    flags |= visibleFlag;
                }
                if (fog->isExplored(node))
                {
                    flags |= exploredFlag;
                }
            }
            fogGrid[(y - minY) * fogGridWidth + (x - minX)] = flags;
        }
    }
}

std::uint8_t FogRenderer::getFogFlags(const MapNode& node) const
{
    const int gridX = node.x - fogGridMinX;
    const int gridY = node.y - fogGridMinY;

    if (gridX < 0 || gridY < 0 || gridX >= fogGridWidth || gridY >= fogGridHeight)
    {
        return 0;
    }

    return fogGrid[gridY * fogGridWidth + gridX];
}

int FogRenderer::getSpriteIndex(const MapNode& node, std::uint8_t clearFlag) const
{
    // A corner is clear if any of the tiles that share it is clear
    int spriteIndex = 0;

    for (const Corner& corner : corners)
    {
        for (Facing dir : corner.neighbors)
        {
            if (getFogFlags(MapUtils::moveInDirection(node, dir, 1)) & clearFlag)
            {
                spriteIndex |= corner.flag;
                break;
            }
        }
    }

    return spriteIndex;
}

}  // namespace Rival
