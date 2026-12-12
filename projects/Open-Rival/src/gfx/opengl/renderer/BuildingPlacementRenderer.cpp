#include "gfx/opengl/renderer/BuildingPlacementRenderer.h"

#include "gfx/opengl/GLWrapper.h"

#include <vector>

#include "application/Resources.h"
#include "entity/Building.h"
#include "entity/components/WallComponent.h"
#include "game/BuildingUtils.h"
#include "game/PassabilityMap.h"
#include "game/PlayerContext.h"
#include "game/PlayerState.h"
#include "gfx/Palette.h"
#include "gfx/PaletteUtils.h"
#include "gfx/RenderUtils.h"
#include "gfx/Spritesheet.h"
#include "gfx/Texture.h"
#include "gfx/opengl/Shaders.h"

namespace Rival {

BuildingPlacementRenderer::BuildingPlacementRenderer(
        const Resources& res, const PlayerContext& playerContext, const PlayerStore& playerStore)
    : res(res)
    , playerContext(playerContext)
    , playerStore(playerStore)
    , paletteTexture(res.getPalette())
    , indicatorRenderable(res.getOverlayTextureAtlas(), maxIndicators)
{
}

void BuildingPlacementRenderer::render(const PathfindingMap& map)
{
    const BuildingType buildingType = playerContext.getBuildingToPlace();
    const MapNode& pos = playerContext.tileUnderMouse;
    if (buildingType == BuildingType::Invalid || !pos.isValid())
    {
        return;
    }

    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, paletteTexture->getId());

    // Indicators are rendered first so that they appear behind the building
    renderIndicators(buildingType, pos, map);
    renderBuilding(buildingType, pos);
}

int BuildingPlacementRenderer::getTxIndex(BuildingType buildingType) const
{
    if (Building::isWall(buildingType))
    {
        // TODO: Should the variant depend on the neighboring walls?
        return WallComponent::getTxIndex(buildingType, WallVariant::A);
    }

    const BuildingDef* buildingDef = res.getBuildingDef(buildingType);
    const Animation* animation = buildingDef ? buildingDef->getAnimation(BuildingAnimationType::Built) : nullptr;
    return animation ? animation->startIndex : 0;
}

void BuildingPlacementRenderer::renderBuilding(BuildingType buildingType, const MapNode& pos)
{
    const auto spritesheet = res.getBuildingSpritesheet(buildingType);
    if (!buildingRenderable || buildingRenderable->spritesheet != spritesheet)
    {
        buildingRenderable = std::make_unique<SpriteRenderable>(spritesheet, 1);
    }

    const glm::vec2 position { RenderUtils::tileToPx_X(pos.x) + RenderUtils::entityDrawOffsetX,
        RenderUtils::tileToPx_Y(pos.x, pos.y) + RenderUtils::entityDrawOffsetY };
    const glm::vec2 size { RenderUtils::entityWidthPx, RenderUtils::entityHeightPx };
    buildingRenderable->setSprites({ { position, size, getTxIndex(buildingType) } });

    const int paletteIndex = PaletteUtils::paletteIndexGame + playerStore.getLocalPlayerId();
    glUniform1f(Shaders::indexedTextureShader.paletteTxYUnitUniformLoc, PaletteUtils::getPaletteTxY(paletteIndex));
    glUniform1f(Shaders::indexedTextureShader.transparentIndex, Palette::globalTransparentColor);
    buildingRenderable->draw();
}

void BuildingPlacementRenderer::renderIndicators(
        BuildingType buildingType, const MapNode& pos, const PathfindingMap& map)
{
    std::vector<AtlasImage> images;
    images.reserve(maxIndicators);

    auto addIndicator = [&](const MapNode& tile,
                                const glm::vec2& offset,
                                const std::string& clearKey,
                                const std::string& blockedKey) {
        const glm::vec2 position { RenderUtils::tileToPx_X(tile.x), RenderUtils::tileToPx_Y(tile.x, tile.y) };
        const glm::vec2 size { RenderUtils::tileWidthPx, RenderUtils::tileHeightPx };
        images.push_back({ position + offset, size, BuildingUtils::isTileClear(tile, map) ? clearKey : blockedKey });
    };

    if (Building::isWall(buildingType))
    {
        // Walls only occupy a single tile, so they have a single indicator
        addIndicator(pos, { 0.f, 0.f }, "img_ui_1047.tga", "img_ui_1042.tga");
    }
    else
    {
        // Corner indicators are rendered half a tile outside the corner that they represent
        constexpr float offsetX = RenderUtils::tileWidthPx / 2.f;
        constexpr float offsetY = RenderUtils::tileHeightPx / 2.f;

        const BuildingFootprint footprint = BuildingUtils::getFootprint(buildingType, pos);
        addIndicator(footprint.west, { -offsetX, 0.f }, "img_ui_1048.tga", "img_ui_1043.tga");
        addIndicator(footprint.north, { 0.f, -offsetY }, "img_ui_1049.tga", "img_ui_1044.tga");
        addIndicator(footprint.east, { offsetX, 0.f }, "img_ui_1050.tga", "img_ui_1045.tga");
        addIndicator(footprint.south, { 0.f, offsetY }, "img_ui_1051.tga", "img_ui_1046.tga");
    }
    indicatorRenderable.setImages(images);

    const int paletteIndex = indicatorRenderable.texAtlas->getPaletteIndex();
    glUniform1f(Shaders::indexedTextureShader.paletteTxYUnitUniformLoc, PaletteUtils::getPaletteTxY(paletteIndex));
    // Unlike other textures, the background of these images uses the first palette color
    glUniform1f(Shaders::indexedTextureShader.transparentIndex, 0.f);
    indicatorRenderable.draw();
}

}  // namespace Rival
