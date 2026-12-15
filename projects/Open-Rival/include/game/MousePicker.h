#pragma once

#include <glm/vec2.hpp>

#include <cstdint>
#include <memory>
#include <utility>

#include "entity/Unit.h"
#include "entity/components/HealthComponent.h"
#include "game/MapUtils.h"
#include "input/Input.h"
#include "utils/EntityUtils.h"

namespace Rival {

class Camera;
class Entity;
class GameCommandInvoker;
class HitboxComponent;
class PlayerStore;
class Rect;
class World;
struct PlayerContext;

/**
 * Class responsible for determining what is under the mouse.
 *
 * Currently this works by reverse-engineering the rendering process and
 * calculating what was rendered at the mouse's position.
 *
 * As an alternative, we could use this strategy:
 * https://www.kamremake.com/devblog/unit-picking/
 *
 * This would be much simpler to understand and maintain, but it would
 * require everything to be rendered twice (once to a texture, using a
 * special mouse-picking shader that encodes information about the rendered
 * game world).
 */
class MousePicker
    : public std::enable_shared_from_this<MousePicker>
    , public HealthListener
    , public UnitStateListener
{
public:
    MousePicker(Camera& camera,
            Rect& viewport,
            World& world,
            PlayerContext& playerContext,
            PlayerStore& playerStore,
            GameCommandInvoker& cmdInvoker,
            const Input& input);

    virtual ~MousePicker() = default;

    void mouseDown(MouseButton button);
    void mouseUp(MouseButton button);
    void handleMouse();

    // Begin HealthListener override
    void onHealthChanged(Entity* entity, int prevValue, int newValue) override;
    void onMaxHealthChanged(Entity* entity, int prevValue, int newValue) override;
    void onHealthDepleted(Entity* entity) override;
    // Begin HealthListener override

    // Begin UnitStateListener override
    void onUnitStateChanged(Unit* unit, const UnitState newState) override;
    // Begin UnitStateListener override

private:
    /** Gets a weak pointer to this MousePicker.
     * NOTE: This requires that this MousePicker was created using std::make_shared. */
    std::weak_ptr<MousePicker> getWeakThis();

    float getMouseInCameraX(float normalizedMouseX);
    float getMouseInCameraY(float normalizedMouseY);

    MapNode getTilePos(float mouseWorldX, float mouseWorldY);

    /** Gets the position in the world (in pixels) of a point in the viewport. */
    glm::vec2 getWorldPosPx(int mouseInViewportX, int mouseInViewportY) const;

    std::weak_ptr<Entity> findEntityUnderMouse(const glm::vec2& worldPosPx, const MapNode& tilePos) const;
    WeakMutableEntityList findEntitiesForDragSelect(const Rect& area) const;

    void selectEntities(WeakMutableEntityList& entities);
    void deselect();

    void onEntityClicked(std::shared_ptr<Entity> clickedEntity);
    void onTileClicked();
    void tryPlaceBuilding();

    const HitboxComponent* getHitboxForEntity(const Entity& e) const;

    void processDragSelectArea();

private:
    /** Logical distance from the tile under the mouse within which to look for entity hitboxes.
     * Hitboxes extend upwards from an entity's tile, far enough for flying units (e.g. Balloon) that the mouse can be
     * ~3 rows north of the entity's tile (6 half-rows), plus a margin for neighbouring columns. */
    static constexpr int entitySearchRadius = 8;

    World& world;
    Camera& camera;
    Rect& viewport;
    PlayerContext& playerContext;
    PlayerStore& playerStore;
    GameCommandInvoker& cmdInvoker;
    const Input& input;

    int mapWidth;
    int mapHeight;
};

}  // namespace Rival
