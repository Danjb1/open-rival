#pragma once

#include <glm/vec2.hpp>

#include <memory>
#include <set>
#include <unordered_map>
#include <unordered_set>

#include "gfx/opengl/renderable/SpriteRenderable.h"
#include "utils/EntityUtils.h"

namespace Rival {

class Camera;
class Entity;
class PlayerStore;
class SpriteComponent;
class Texture;
class TextureStore;
struct PlayerContext;

/**
 * Class responsible for rendering Entities.
 */
class EntityRenderer
{
public:
    EntityRenderer(
            const TextureStore& textureStore, const PlayerContext& playerContext, const PlayerStore& playerStore);

    // Prevent copying
    EntityRenderer(const EntityRenderer&) = delete;
    EntityRenderer& operator=(const EntityRenderer&) = delete;

    void render(const Camera& camera, const EntityContainer& entityContainer, float timeSinceLastUpdate);

    static glm::vec2 getLerpOffset(const Entity& entity, float timeSinceLastUpdate);

private:
    void cleanUpStaleRenderables(const std::unordered_set<int>& validEntityIds);
    bool isEntityVisible(const Entity& entity, const Camera& camera) const;
    void renderEntity(const Entity& entity, float timeSinceLastUpdate);
    SpriteRenderable* findOrCreateSpriteRenderable(int entityId, const SpriteComponent* spriteComponent);
    bool needsUpdate(const Entity& entity, const SpriteComponent& spriteComponent) const;
    void sendDataToGpu(const Entity& entity,
            const SpriteComponent& spriteComponent,
            const SpriteRenderable& spriteRenderable,
            float timeSinceLastUpdate) const;
    bool shouldRenderHitboxes() const;
    bool isEntityUnderMouse(const Entity& entity) const;
    void renderHitbox(const Entity& entity) const;

private:
    static constexpr int numHitboxSprites = 4;

    std::shared_ptr<const Texture> paletteTexture;
    const PlayerContext& playerContext;
    const PlayerStore& playerStore;

    /** Map of Entity ID -> SpriteRenderable */
    std::unordered_map<int, std::unique_ptr<SpriteRenderable>> entitySpriteRenderables;

    /** IDs of all Entities that exist this frame.
     * This is a member so that its memory can be reused each frame. */
    std::unordered_set<int> currentEntityIds;

    /** IDs of all Entities selected this frame. */
    std::set<int> selectedEntityIds;

    SpriteRenderable hitboxRenderable;
};

}  // namespace Rival
