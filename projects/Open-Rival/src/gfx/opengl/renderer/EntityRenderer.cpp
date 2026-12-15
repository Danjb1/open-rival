#include "gfx/opengl/renderer/EntityRenderer.h"

#include "gfx/opengl/GLWrapper.h"

#include <algorithm>  // std::min
#include <vector>

#include "application/Resources.h"
#include "entity/Effect.h"
#include "entity/Entity.h"
#include "entity/Projectile.h"
#include "entity/components/ColorComponent.h"
#include "entity/components/HitboxComponent.h"
#include "entity/components/MovementComponent.h"
#include "entity/components/OwnerComponent.h"
#include "entity/components/ProjectileMovementComponent.h"
#include "entity/components/SpriteComponent.h"
#include "game/MapUtils.h"
#include "game/Pathfinding.h"
#include "game/PlayerContext.h"
#include "game/PlayerState.h"
#include "gfx/Camera.h"
#include "gfx/Palette.h"
#include "gfx/PaletteUtils.h"
#include "gfx/RenderUtils.h"
#include "gfx/Spritesheet.h"
#include "gfx/Texture.h"
#include "gfx/opengl/Shaders.h"

namespace Rival {

EntityRenderer::EntityRenderer(
        const TextureStore& textureStore, const PlayerContext& playerContext, const PlayerStore& playerStore)
    : paletteTexture(textureStore.getPalette())
    , playerContext(playerContext)
    , playerStore(playerStore)
    , hitboxRenderable(textureStore.getHitboxSpritesheet(), numHitboxSprites)
{
}

void EntityRenderer::render(const Camera& camera, const EntityContainer& entityContainer, float timeSinceLastUpdate)
{
    // Clearing keeps the allocated memory, so we don't need to allocate it again every frame
    currentEntityIds.clear();
    entitiesAboveFog.clear();

    selectedEntityIds = playerContext.getSelectedEntityIds();

    entityContainer.forEachEntity([&](const auto& entity) {
        currentEntityIds.insert(entity->getId());
        if (!isEntityVisible(*entity, camera))
        {
            return;
        }
        if (isRenderedAboveFog(*entity))
        {
            entitiesAboveFog.push_back(entity.get());
            return;
        }
        renderEntity(*entity, timeSinceLastUpdate);
    });

    cleanUpStaleRenderables(currentEntityIds);
    restoreDefaultUniforms();
}

void EntityRenderer::renderAboveFog(float timeSinceLastUpdate)
{
    if (entitiesAboveFog.empty())
    {
        return;
    }

    for (const Entity* entity : entitiesAboveFog)
    {
        renderEntity(*entity, timeSinceLastUpdate);
    }

    restoreDefaultUniforms();
}

bool EntityRenderer::isRenderedAboveFog(const Entity& entity)
{
    const Effect* effect = entity.as<Effect>();
    return effect && effect->getLayer() == EffectDef::Layer::AboveFog;
}

void EntityRenderer::restoreDefaultUniforms() const
{
    // Restore the default palette
    glUniform1f(Shaders::worldShader.paletteTxYUnitUniformLoc, 0);
    glUniform1i(Shaders::worldShader.teamColorIndexUniformLoc, -1);
}

void EntityRenderer::cleanUpStaleRenderables(const std::unordered_set<int>& validEntityIds)
{
    for (auto it = entitySpriteRenderables.begin(); it != entitySpriteRenderables.end();)
    {
        int entityId = it->first;

        if (validEntityIds.find(entityId) == validEntityIds.cend())
        {
            // Entity ID for this SpriteRenderable is no longer valid!
            // This should call the SpriteRenderable destructor.
            it = entitySpriteRenderables.erase(it);
        }
        else
        {
            ++it;
        }
    }
}

bool EntityRenderer::isEntityVisible(const Entity& entity, const Camera& camera) const
{
    if (!entity.isVisible())
    {
        return false;
    }

    // Find the centre of this Entity's tile, in Camera units
    const MapNode& pos = entity.getPos();
    float x = static_cast<float>(pos.x + Camera::tileWidth / 2.0f);
    float y = static_cast<float>(pos.y + Camera::tileHeight / 2.0f);

    // Add some tolerance in all directions to approximate the area where
    // the Entity would be rendered. This is quicker and simpler than
    // trying to calculate the precise rendered position of the Entity,
    // but it may result in some Entities being rendered offscreen.
    float width = RenderUtils::pxToCamera_X(RenderUtils::entityWidthPx);
    float height = RenderUtils::pxToCamera_Y(RenderUtils::entityHeightPx);
    float x1 = x - width / 2.0f;
    float y1 = y - height / 2.0f;
    float x2 = x + width / 2.0f;
    float y2 = y + height / 2.0f;

    // Check if any corner of this area is visible
    return camera.contains(x1, y1) || camera.contains(x2, y1) || camera.contains(x2, y2) || camera.contains(x1, y2);
}

SpriteRenderable* EntityRenderer::findOrCreateSpriteRenderable(int entityId, const SpriteComponent* spriteComponent)
{
    // We use `try_emplace` here - instead of a `find` and subsequent `emplace` - to avoid duplicate lookups.
    // However, we don't want to create a SpriteRenderable if we don't need to (since it allocates resources on the
    // GPU), so initially we just insert a nullptr.
    auto [iter, inserted] = entitySpriteRenderables.try_emplace(entityId);
    if (inserted)
    {
        // entityId was not present - *now* we can create our SpriteRenderable
        iter->second = std::make_unique<SpriteRenderable>(spriteComponent->getSpritesheet(), 1);
    }
    return iter->second.get();
}

void EntityRenderer::renderEntity(const Entity& entity, float timeSinceLastUpdate)
{
    // Get this Entity's SpriteComponent
    const SpriteComponent* spriteComponent = entity.getComponent<SpriteComponent>(SpriteComponent::key);

    // Entities without a SpriteComponent cannot be rendered
    if (!spriteComponent)
    {
        return;
    }

    // Retrieve or create a SpriteRenderable for this Entity
    const SpriteRenderable* renderable = findOrCreateSpriteRenderable(entity.getId(), spriteComponent);
    if (!renderable)
    {
        return;
    }

    // Determine team colors.
    // Entities always use the default palette; team color pixels (as determined by the mask) are recolored.
    int teamColorsIndex = -1;
    const auto colorComponent = entity.getComponent<ColorComponent>(ColorComponent::key);
    const auto& teamColorMask = spriteComponent->getSpritesheet()->teamColorMask;
    if (colorComponent && teamColorMask)
    {
        const bool isSelected = selectedEntityIds.contains(entity.getId());
        teamColorsIndex = colorComponent->getTeamColorsIndex(isSelected);
        glActiveTexture(GL_TEXTURE2);
        glBindTexture(GL_TEXTURE_2D, teamColorMask->getId());
    }
    glUniform1i(Shaders::worldShader.teamColorIndexUniformLoc, teamColorsIndex);
    glUniform1f(
            Shaders::worldShader.paletteTxYUnitUniformLoc, PaletteUtils::getPaletteTxY(PaletteUtils::paletteIndexGame));

    // Use textures
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, renderable->getTextureId());
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, paletteTexture->getId());

    // Bind vertex array
    glBindVertexArray(renderable->getVao());

    // Update the data on the GPU
    if (needsUpdate(entity, *spriteComponent))
    {
        sendDataToGpu(entity, *spriteComponent, *renderable, timeSinceLastUpdate);
    }

    // Render
    glDrawElements(renderable->getDrawMode(), renderable->getIndicesPerSprite(), GL_UNSIGNED_INT, nullptr);

    // Render hitbox
    if (shouldRenderHitboxes() && isEntityUnderMouse(entity))
    {
        glUniform1i(Shaders::worldShader.teamColorIndexUniformLoc, -1);  // Hitboxes have no team colors
        renderHitbox(entity);
    }
}

bool EntityRenderer::needsUpdate(const Entity& entity, const SpriteComponent& spriteComponent) const
{
    return entity.moved || spriteComponent.dirty;
}

void EntityRenderer::sendDataToGpu(const Entity& entity,
        const SpriteComponent& spriteComponent,
        const SpriteRenderable& renderable,
        float timeSinceLastUpdate) const
{
    // Determine the frame of the texture to be rendered
    int txIndex = spriteComponent.getTxIndex();

    // Sprites smaller than an entity are centred within the entity's bounds
    const float width = static_cast<float>(renderable.spritesheet->getWidth());
    const float height = static_cast<float>(renderable.spritesheet->getHeight());

    // Define vertex positions
    const MapNode& pos = entity.getPos();
    float x1 = static_cast<float>(RenderUtils::tileToPx_X(pos.x));
    float y1 = static_cast<float>(RenderUtils::tileToPx_Y(pos.x, pos.y));
    x1 += RenderUtils::entityDrawOffsetX + (RenderUtils::entityWidthPx - width) / 2.f;
    y1 += RenderUtils::entityDrawOffsetY + (RenderUtils::entityHeightPx - height) / 2.f;
    x1 += spriteComponent.getOffset().x;
    y1 += spriteComponent.getOffset().y;

    glm::vec2 lerpOffset = getLerpOffset(entity, timeSinceLastUpdate);
    spriteComponent.lastLerpOffset = lerpOffset;
    x1 += lerpOffset.x;
    y1 += lerpOffset.y;

    const float x2 = x1 + width;
    const float y2 = y1 + height;
    float z = RenderUtils::getEntityZ(pos.x, pos.y) + entity.getZOffset();

    std::vector<GLfloat> vertexData = {
        /* clang-format off */
        x1, y1, z,
        x2, y1, z,
        x2, y2, z,
        x1, y2, z
        /* clang-format on */
    };

    // Determine texture co-ordinates
    std::vector<GLfloat> texCoords = renderable.spritesheet->getTexCoords(txIndex);

    // Upload position data
    glBindBuffer(GL_ARRAY_BUFFER, renderable.getPositionVbo());
    const int positionBufferSize = static_cast<int>(vertexData.size() * sizeof(GLfloat));
    glBufferSubData(GL_ARRAY_BUFFER, 0, positionBufferSize, vertexData.data());

    // Upload tex co-ord data
    glBindBuffer(GL_ARRAY_BUFFER, renderable.getTexCoordVbo());
    const int texCoordBufferSize = static_cast<int>(texCoords.size() * sizeof(GLfloat));
    glBufferSubData(GL_ARRAY_BUFFER, 0, texCoordBufferSize, texCoords.data());

    // Clear the dirty flag now that the GPU is up to date
    spriteComponent.dirty = false;
}

/**
 * Gets the pixel offset to apply to an Entity's position to account for movement between tiles.
 *
 * For units, this takes into account the unit's current movement and also the amount of time that has elapsed since the
 * last logical update (to support high refresh rates).
 *
 * Due to the way tiles overlap, diagonal moves only actually span half a tile, in terms of pixels.
 */
glm::vec2 EntityRenderer::getLerpOffset(const Entity& entity, float timeSinceLastUpdate)
{
    glm::vec2 offset = { 0.f, 0.f };

    // Game logic times are measured in milliseconds
    const float timeSinceLastUpdateMs = timeSinceLastUpdate * 1000.f;

    // Special handling for projectiles
    const ProjectileMovementComponent* projectileMoveComponent =
            entity.getComponent<ProjectileMovementComponent>(ProjectileMovementComponent::key);
    if (projectileMoveComponent)
    {
        return projectileMoveComponent->getRenderOffset(timeSinceLastUpdateMs);
    }

    // See if the Entity can move
    const MovementComponent* moveComponent = entity.getComponent<MovementComponent>(MovementComponent::key);
    if (!moveComponent)
    {
        return offset;
    }

    // See if the Entity is currently moving
    const Movement& movement = moveComponent->getMovement();
    if (!movement.isValid())
    {
        return offset;
    }

    // Determine the direction of movement
    const Facing dir = MapUtils::getDir(movement.start, movement.destination);

    // Determine the overall "progress" through the movement (0-1)
    const float timeElapsed = movement.timeElapsed + timeSinceLastUpdateMs;
    float progress = std::min(static_cast<float>(timeElapsed) / movement.timeRequired, 1.f);

    if (movement.isPastHalfway())
    {
        // Once an Entity has passed the halfway point of its movement, it is considered to be in the new tile.
        // But since progress is measured from the previous tile, we need to visually "undo" this movement otherwise
        // the entity will jump ahead.
        progress -= 1.f;
    }

    // Determine x-offset
    if (dir == Facing::East)
    {
        offset.x = progress * RenderUtils::tileWidthPx;
    }
    else if (dir == Facing::West)
    {
        offset.x = -progress * RenderUtils::tileWidthPx;
    }
    else if (dir == Facing::NorthEast || dir == Facing::SouthEast)
    {
        offset.x = progress * 0.5f * RenderUtils::tileWidthPx;
    }
    else if (dir == Facing::NorthWest || dir == Facing::SouthWest)
    {
        offset.x = -progress * 0.5f * RenderUtils::tileWidthPx;
    }

    // Determine y-offset
    if (dir == Facing::North)
    {
        offset.y = -progress * RenderUtils::tileHeightPx;
    }
    else if (dir == Facing::South)
    {
        offset.y = progress * RenderUtils::tileHeightPx;
    }
    else if (dir == Facing::NorthEast || dir == Facing::NorthWest)
    {
        offset.y = -progress * 0.5f * RenderUtils::tileHeightPx;
    }
    else if (dir == Facing::SouthEast || dir == Facing::SouthWest)
    {
        offset.y = progress * 0.5f * RenderUtils::tileHeightPx;
    }

    return offset;
}

bool EntityRenderer::shouldRenderHitboxes() const
{
    return playerContext.getCurrentAction() == PlayerAction::None;
}

bool EntityRenderer::isEntityUnderMouse(const Entity& entity) const
{
    if (const auto& entityUnderMouse = playerContext.weakEntityUnderMouse.lock())
    {
        return entity.getId() == entityUnderMouse->getId();
    }

    return false;
}

void EntityRenderer::renderHitbox(const Entity& entity) const
{
    const HitboxComponent* hitboxComponent = entity.getComponent<HitboxComponent>(HitboxComponent::key);
    if (!hitboxComponent)
    {
        // Not all entities have a hitbox, e.g. buildings
        return;
    }

    auto* healthComponent = entity.getComponent<HealthComponent>();
    if (healthComponent && healthComponent->isDead())
    {
        // Don't render hitboxes for dead entities
        return;
    }

    const Rect& hitbox = hitboxComponent->getHitbox();
    const OwnerComponent* ownerComp = entity.getComponent<OwnerComponent>(OwnerComponent::key);
    const bool isSelf = ownerComp && playerStore.isLocalPlayer(ownerComp->getPlayerId());
    const int baseTexCoord = isSelf ? 0 : 4;  // Use red hitbox for enemies

    // Use textures
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, hitboxRenderable.getTextureId());
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, paletteTexture->getId());

    // Bind vertex array
    glBindVertexArray(hitboxRenderable.getVao());

    // Prepare data for GPU
    std::vector<GLfloat> positions;
    positions.reserve(static_cast<std::size_t>(
            SpriteRenderable::numVerticesPerSprite * SpriteRenderable::numVertexDimensions * numHitboxSprites));
    std::vector<GLfloat> texCoords;
    texCoords.reserve(static_cast<std::size_t>(
            SpriteRenderable::numVerticesPerSprite * SpriteRenderable::numTexCoordDimensions * numHitboxSprites));

    // Top-left corner
    {
        float x1 = hitbox.x;
        float y1 = hitbox.y;
        float x2 = x1 + RenderUtils::hitboxSpriteWidthPx;
        float y2 = y1 + RenderUtils::hitboxSpriteHeightPx;
        float z = RenderUtils::zHitbox;
        std::vector<GLfloat> newPositions = {
            /* clang-format off */
            x1, y1, z,
            x2, y1, z,
            x2, y2, z,
            x1, y2, z
            /* clang-format on */
        };
        positions.insert(positions.cend(), newPositions.cbegin(), newPositions.cend());

        std::vector<GLfloat> newTexCoords = hitboxRenderable.spritesheet->getTexCoords(baseTexCoord + 0);
        texCoords.insert(texCoords.cend(), newTexCoords.cbegin(), newTexCoords.cend());
    }

    // Top-right corner
    {
        float x1 = hitbox.x + hitbox.width - RenderUtils::hitboxSpriteUsefulWidthPx;
        float y1 = hitbox.y;
        float x2 = x1 + RenderUtils::hitboxSpriteWidthPx;
        float y2 = y1 + RenderUtils::hitboxSpriteHeightPx;
        float z = RenderUtils::zHitbox;
        std::vector<GLfloat> newPositions = {
            /* clang-format off */
            x1, y1, z,
            x2, y1, z,
            x2, y2, z,
            x1, y2, z
            /* clang-format on */
        };
        positions.insert(positions.cend(), newPositions.cbegin(), newPositions.cend());

        std::vector<GLfloat> newTexCoords = hitboxRenderable.spritesheet->getTexCoords(baseTexCoord + 1);
        texCoords.insert(texCoords.cend(), newTexCoords.cbegin(), newTexCoords.cend());
    }

    // Bottom-right corner
    {
        float x1 = hitbox.x + hitbox.width - RenderUtils::hitboxSpriteUsefulWidthPx;
        float y1 = hitbox.y + hitbox.height - RenderUtils::hitboxSpriteUsefulHeightPx;
        float x2 = x1 + RenderUtils::hitboxSpriteWidthPx;
        float y2 = y1 + RenderUtils::hitboxSpriteHeightPx;
        float z = RenderUtils::zHitbox;
        std::vector<GLfloat> newPositions = {
            /* clang-format off */
            x1, y1, z,
            x2, y1, z,
            x2, y2, z,
            x1, y2, z
            /* clang-format on */
        };
        positions.insert(positions.cend(), newPositions.cbegin(), newPositions.cend());

        std::vector<GLfloat> newTexCoords = hitboxRenderable.spritesheet->getTexCoords(baseTexCoord + 2);
        texCoords.insert(texCoords.cend(), newTexCoords.cbegin(), newTexCoords.cend());
    }

    // Bottom-left corner
    {
        float x1 = hitbox.x;
        float y1 = hitbox.y + hitbox.height - RenderUtils::hitboxSpriteUsefulHeightPx;
        float x2 = x1 + RenderUtils::hitboxSpriteWidthPx;
        float y2 = y1 + RenderUtils::hitboxSpriteHeightPx;
        float z = RenderUtils::zHitbox;
        std::vector<GLfloat> newPositions = {
            /* clang-format off */
            x1, y1, z,
            x2, y1, z,
            x2, y2, z,
            x1, y2, z
            /* clang-format on */
        };
        positions.insert(positions.cend(), newPositions.cbegin(), newPositions.cend());

        std::vector<GLfloat> newTexCoords = hitboxRenderable.spritesheet->getTexCoords(baseTexCoord + 3);
        texCoords.insert(texCoords.cend(), newTexCoords.cbegin(), newTexCoords.cend());
    }

    // Upload position data
    glBindBuffer(GL_ARRAY_BUFFER, hitboxRenderable.getPositionVbo());
    int positionBufferSize = static_cast<int>(positions.size() * sizeof(GLfloat));
    glBufferSubData(GL_ARRAY_BUFFER, 0, positionBufferSize, positions.data());

    // Upload tex co-ord data
    glBindBuffer(GL_ARRAY_BUFFER, hitboxRenderable.getTexCoordVbo());
    int texCoordBufferSize = static_cast<int>(texCoords.size() * sizeof(GLfloat));
    glBufferSubData(GL_ARRAY_BUFFER, 0, texCoordBufferSize, texCoords.data());

    // Render
    glDrawElements(hitboxRenderable.getDrawMode(),
            hitboxRenderable.getIndicesPerSprite() * numHitboxSprites,
            GL_UNSIGNED_INT,
            nullptr);
}

}  // namespace Rival
