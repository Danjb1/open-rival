#include "game/MousePicker.h"

#include <algorithm>  // min, max
#include <cstdint>
#include <cstdlib>  // abs

#include "commands/GameCommand.h"
#include "commands/PlaceBuildingCommand.h"
#include "entity/Building.h"
#include "entity/Entity.h"
#include "entity/components/FlyerComponent.h"
#include "entity/components/HitboxComponent.h"
#include "entity/components/InteractionComponent.h"
#include "entity/components/MovementComponent.h"
#include "entity/components/OwnerComponent.h"
#include "game/BuildingUtils.h"
#include "game/MapUtils.h"
#include "game/PlayerContext.h"
#include "game/PlayerState.h"
#include "game/World.h"
#include "gfx/Camera.h"
#include "gfx/RenderUtils.h"
#include "utils/LogUtils.h"
#include "utils/MathUtils.h"
#include "utils/MouseUtils.h"
#include "utils/Rect.h"

namespace Rival {

MousePicker::MousePicker(Camera& camera,
        Rect& viewport,
        World& world,
        PlayerContext& playerContext,
        PlayerStore& playerStore,
        GameCommandInvoker& cmdInvoker,
        const Input& input)
    : camera(camera)
    , viewport(viewport)
    , world(world)
    , playerContext(playerContext)
    , playerStore(playerStore)
    , cmdInvoker(cmdInvoker)
    , input(input)
    , mapWidth(world.getWidth())
    , mapHeight(world.getHeight())
{
}

std::weak_ptr<MousePicker> MousePicker::getWeakThis()
{
    return std::dynamic_pointer_cast<MousePicker>(shared_from_this());
}

void MousePicker::mouseDown(MouseButton button)
{
    if (button != MouseButton::Left)
    {
        return;
    }

    // Get the mouse position relative to the window, in pixels
    glm::ivec2 mousePos = input.getMousePosition();
    int mouseX = mousePos.x;
    int mouseY = mousePos.y;

    // Abort if the mouse is outside the viewport
    if (!viewport.contains(mouseX, mouseY))
    {
        return;
    }

    if (playerContext.getCurrentAction() == PlayerAction::None)
    {
        // Start drag-select
        playerContext.dragSelect.startX = mouseX;
        playerContext.dragSelect.startY = mouseY;
        playerContext.dragSelect.endX = mouseX;
        playerContext.dragSelect.endY = mouseY;
    }
}

void MousePicker::mouseUp(MouseButton button)
{
    if (button == MouseButton::Left)
    {
        // Drag-select
        if (playerContext.getCurrentAction() == PlayerAction::DragSelect)
        {
            processDragSelectArea();
            playerContext.setCurrentAction(PlayerAction::None);
            return;
        }

        // Get the mouse position relative to the window, in pixels
        glm::ivec2 mousePos = input.getMousePosition();
        int mouseX = mousePos.x;
        int mouseY = mousePos.y;

        // Building placement (this continues until the building is placed, or placement is cancelled)
        if (playerContext.getCurrentAction() == PlayerAction::PlaceBuilding)
        {
            if (viewport.contains(mouseX, mouseY))
            {
                tryPlaceBuilding();
            }
            return;
        }

        // Abort if the mouse is outside the viewport
        if (!viewport.contains(mouseX, mouseY))
        {
            playerContext.setCurrentAction(PlayerAction::None);
            return;
        }

        // Single click
        if (const auto entityUnderMouse = playerContext.weakEntityUnderMouse.lock())
        {
            onEntityClicked(entityUnderMouse);
        }
        else
        {
            onTileClicked();
        }

        playerContext.setCurrentAction(PlayerAction::None);
    }
    else if (button == MouseButton::Middle)
    {
        PassabilityMap* passabilityMap = world.getPassabilityMap();
        LOG_DEBUG("tile at {}, {} has passability: {}",
                playerContext.tileUnderMouse.x,
                playerContext.tileUnderMouse.y,
                EnumUtils::toIntegral(passabilityMap->getPassability(playerContext.tileUnderMouse)));
    }
    else if (button == MouseButton::Right)
    {
        // Exiting building placement should not affect the selection
        if (playerContext.getCurrentAction() != PlayerAction::PlaceBuilding)
        {
            deselect();
        }
        playerContext.setCurrentAction(PlayerAction::None);
    }
}

void MousePicker::handleMouse()
{
    // Get the mouse position relative to the window, in pixels
    glm::ivec2 mousePos = input.getMousePosition();
    int mouseX = mousePos.x;
    int mouseY = mousePos.y;

    // Drag-select
    if (playerContext.dragSelect.isActive())
    {
        // Don't allow the drag-select area to extend outside the viewport
        playerContext.dragSelect.endX =
                std::clamp(mouseX, static_cast<int>(viewport.x), static_cast<int>(viewport.x + viewport.width));
        playerContext.dragSelect.endY =
                std::clamp(mouseY, static_cast<int>(viewport.y), static_cast<int>(viewport.y + viewport.height));

        if (playerContext.dragSelect.isValid())
        {
            playerContext.setCurrentAction(PlayerAction::DragSelect);
        }

        return;
    }

    // Abort if the mouse is outside the viewport
    if (!viewport.contains(mouseX, mouseY))
    {
        return;
    }

    // Calculate the mouse position relative to the viewport, in pixels
    int mouseInViewportX = MouseUtils::getMouseInViewportX(mouseX, viewport);
    int mouseInViewportY = MouseUtils::getMouseInViewportY(mouseY, viewport);

    // Calculate the mouse position relative to the viewport,
    // in the range 0-1.
    float normalizedMouseX = MouseUtils::getNormalizedMouseInViewportX(mouseX, viewport);
    float normalizedMouseY = MouseUtils::getNormalizedMouseInViewportY(mouseY, viewport);

    // Calculate the mouse position in camera units
    float mouseCameraX = getMouseInCameraX(normalizedMouseX);
    float mouseCameraY = getMouseInCameraY(normalizedMouseY);

    // Figure out what's under the mouse
    playerContext.mouseInWorldPx = getWorldPosPx(mouseInViewportX, mouseInViewportY);
    playerContext.tileUnderMouse = getTilePos(mouseCameraX, mouseCameraY);
    playerContext.weakEntityUnderMouse =
            findEntityUnderMouse(playerContext.mouseInWorldPx, playerContext.tileUnderMouse);
}

float MousePicker::getMouseInCameraX(float normalizedMouseX)
{
    return camera.getLeft() + normalizedMouseX * camera.getWidth();
}

float MousePicker::getMouseInCameraY(float normalizedMouseY)
{
    return camera.getTop() + normalizedMouseY * camera.getHeight();
}

MapNode MousePicker::getTilePos(float mouseCameraX, float mouseCameraY)
{

    /*
     * The goal here is to reverse-engineer the rendering process to figure
     * out which tile contains the given point.
     *
     * Here is a visual representation of what we're dealing with:
     *
     *      0            1            2            3            4
     *      +------------+------------+------------+------------+
     *      |         #  |  #         |         #  |  #         |
     *      |      #     |     #      |      #     |     #      |
     *      |   #        |        #   |   #        |        #   |
     *      |<-----------A----------->|<-----------C----------->|
     *      |   #        |        #   |   #        |        #   |
     *      |      #     |     #      |      #     |     #      |
     *      |         #  |  #         |         #  |  #         |
     *      +------------+------------B------------+------------+
     *      |         #  |  #         |         #  |  #         |
     *      |      #     |     #      |      #     |     #      |
     *      |   #        |        #   |   #        |        #   |
     *      |<-----------+----------->|<-----------+----------->|
     *
     * Here, A and C represent even-column tiles, and B represents an
     * odd-column tile. Notice how B is offset in the y-axis; this is
     * something we will need to take into account.
     *
     * Notice also how each tile is framed in a rectangle, each rectangle
     * is divided into 4 quadrants, and each of these quadrants includes
     * a tile boundary. Therefore, even if we know which quadrant the point
     * is in, we still need to figure out which side of the tile boundary
     * it lies on.
     */

    // Get the naive tile position.
    // If our tiles were arranged in a regular axis-aligned grid then this
    // would be sufficient, but since they are diamond-shaped and
    // positioned in a zigzag pattern, we will need to make further
    // adjustments. However, this is a good starting point as it basically
    // tells us which quadrant we are in.
    int tileX = static_cast<int>(mouseCameraX);
    int tileY = static_cast<int>(mouseCameraY);

    // Get the "remainder" (just the decimal part of the world position).
    // Because of the way the tiles overlap, offsetX now ranges from 0-1,
    // where 0 is the left of a tile and 1 is the CENTRE of a tile; going
    // past the centre of a tile actually puts us in the next tile over
    // (tileX + 1). This means we are always considering only the LEFT side
    // of a tile. The meaning of offsetY is more complicated due to the
    // zigzagging tile positioning (keep reading).
    float offsetX = mouseCameraX - tileX;
    float offsetY = mouseCameraY - tileY;

    // Now that we know our naive tile co-ordinates and the mouse offset
    // within that tile, we can figure out the real tile. Based on the
    // quadrant, and which side of the tile boundary we are on, we can
    // figure out what adjustments we need to make to our naive tile
    // co-ordinates.
    if (MapUtils::isUpperTile(tileX))
    {

        // Even-column tiles are positioned "normally" (no extra y-offset).
        // This results in an offsetY of:
        //  - 0 at the top of the tile
        //  - 1 at the bottom of the tile

        if (offsetY < 0.5f)
        {
            // Top-left quadrant
            //  => Diagonal: 2y + x = 1
            if (2 * offsetY + offsetX < 1)
            {
                tileX--;
                tileY--;
            }
        }
        else
        {
            // Bottom-left quadrant
            //  => Diagonal: 2y - x = 1
            if (2 * offsetY - offsetX > 1)
            {
                tileX--;
            }
        }
    }
    else
    {

        // Odd-column tiles are positioned with an extra y-offset.
        // This results in an offsetY of:
        //  - 0 at the CENTRE of a tile
        //  - 0.5 at the bottom of that tile
        //  - 1 at the centre of the next tile down

        if (offsetY < 0.5f)
        {
            // Bottom-left quadrant
            //  => Diagonal: 2y - x = 0
            if (2 * offsetY - offsetX > 0)
            {
                tileX--;
            }
            else
            {
                tileY--;
            }
        }
        else
        {
            // Top-left quadrant
            //  => Diagonal: 2y + x = 2
            if (2 * offsetY + offsetX < 2)
            {
                tileX--;
            }
        }
    }

    // By this point tileX and tileY are correct,
    // but we should limit them to the level bounds
    tileX = MathUtils::clampi(tileX, 0, mapWidth - 1);
    tileY = MathUtils::clampi(tileY, 0, mapHeight - 1);

    return { tileX, tileY };
}

glm::vec2 MousePicker::getWorldPosPx(int mouseInViewportX, int mouseInViewportY) const
{
    // Find the camera position, in pixels
    float cameraX_px = RenderUtils::cameraToPx_X(camera.getLeft());
    float cameraY_px = RenderUtils::cameraToPx_Y(camera.getTop());

    // Reverse the camera transform
    float zoom = camera.getZoom();
    return { cameraX_px + (mouseInViewportX / zoom), cameraY_px + (mouseInViewportY / zoom) };
}

std::weak_ptr<Entity> MousePicker::findEntityUnderMouse(const glm::vec2& worldPosPx, const MapNode& tilePos) const
{
    // First, check to see if the mouse is inside an entity's hitbox.
    // As an optimisation, we only bother checking entities near the mouse position.
    const auto entitiesNearMouse = world.getMutableEntitiesInRadius(tilePos, entitySearchRadius);
    std::shared_ptr<Entity> selectedEntity;
    for (const auto& e : entitiesNearMouse)
    {
        const HitboxComponent* hitboxComponent = getHitboxForEntity(*e);
        if (!hitboxComponent)
        {
            continue;
        }

        const Rect& hitbox = hitboxComponent->getHitbox();
        if (hitbox.contains(worldPosPx.x, worldPosPx.y))
        {
            selectedEntity = e;

            // Don't break unless we've found a flying unit.
            // Flying unit hitboxes may overlap with units behind them, but the flying unit should take priority.
            if (auto* flyer = e->getComponent<FlyerComponent>())
            {
                break;
            }
        }
    }

    // If we found an entity already, we're done
    if (selectedEntity)
    {
        return selectedEntity;
    }

    // Special case for buildings: if we didn't find an entity, check for buildings at the clicked tile.
    // This is how the original game works; buildings do not use a bespoke hitbox.
    const auto entitiesInTile = world.getMutableEntitiesAt(tilePos);
    for (const auto& e : entitiesInTile)
    {
        if (e->as<Building>())
        {
            return e;
        }
    }

    // No entity found
    return {};
}

WeakMutableEntityList MousePicker::findEntitiesForDragSelect(const Rect& area) const
{
    WeakMutableEntityList entitiesInArea;

    // TODO: We could optimise this by considering only Entities that were rendered in the previous frame.
    const auto entities = world.getMutableEntities();
    for (const auto& e : entities)
    {
        const HitboxComponent* hitboxComponent = getHitboxForEntity(*e);
        if (!hitboxComponent)
        {
            continue;
        }

        const auto& owner = e->getComponent<OwnerComponent>(OwnerComponent::key);
        if (!owner || !playerStore.isLocalPlayer(owner->getPlayerId()))
        {
            // Only locally-owned entities can be selected by drag-select
            continue;
        }

        const Rect& hitbox = hitboxComponent->getHitbox();
        if (area.intersects(hitbox))
        {
            entitiesInArea.push_back(e);
        }
    }

    return entitiesInArea;
}

const HitboxComponent* MousePicker::getHitboxForEntity(const Entity& e) const
{
    if (!e.isVisible())
    {
        // Can't select invisible entities
        return nullptr;
    }

    auto* healthComponent = e.getComponent<HealthComponent>();
    if (healthComponent && healthComponent->isDead())
    {
        // Can't select dead entities
        return nullptr;
    }

    return e.getComponent<HitboxComponent>();
}

void MousePicker::selectEntities(WeakMutableEntityList& entities)
{
    // Clean up the old selection
    for (const auto& weakSelectedEntity : playerContext.weakSelectedEntities)
    {
        const auto& selectedEntity = weakSelectedEntity.lock();
        if (!selectedEntity)
        {
            // Selected entity no longer exists
            continue;
        }

        if (const auto healthComponent = selectedEntity->getComponent<HealthComponent>())
        {
            healthComponent->removeListener(getWeakThis());
        }

        if (Unit* unit = selectedEntity->as<Unit>())
        {
            unit->removeStateListener(getWeakThis());
        }
    }

    playerContext.weakSelectedEntities = entities;
    bool isLeader = true;

    // Prepare the new selection
    for (const auto& weakSelectedEntity : playerContext.weakSelectedEntities)
    {
        const auto& selectedEntity = weakSelectedEntity.lock();
        if (!selectedEntity)
        {
            // Selected entity no longer exists (should never happen since they've just been selected!)
            continue;
        }

        if (const auto interactionComponent = selectedEntity->getComponent<InteractionComponent>())
        {
            interactionComponent->onSelected(playerStore, isLeader);
        }

        if (const auto healthComponent = selectedEntity->getComponent<HealthComponent>())
        {
            healthComponent->addListener(getWeakThis());
        }

        if (Unit* unit = selectedEntity->as<Unit>())
        {
            unit->addStateListener(getWeakThis());
        }

        // TODO: Also listen for when entity is removed from world (e.g. boarding a vehicle)

        // TMP: For now, the first unit in the selection is the leader
        isLeader = false;
    }
}

void MousePicker::deselect()
{
    playerContext.weakSelectedEntities.clear();
}

void MousePicker::onEntityClicked(std::shared_ptr<Entity> clickedEntity)
{
    std::shared_ptr<Entity> selectedEntity = playerContext.getFirstSelectedEntity().lock();
    const auto selectedOwnerComp = selectedEntity ? selectedEntity->getComponent<OwnerComponent>() : nullptr;
    const bool isOwnUnitSelected = selectedOwnerComp && playerStore.isLocalPlayer(selectedOwnerComp->getPlayerId())
            && !playerContext.isBuildingSelected();

    const auto targetOwnerComp = clickedEntity->getComponent<OwnerComponent>();
    const bool wasOwnUnitClicked = targetOwnerComp && playerStore.isLocalPlayer(targetOwnerComp->getPlayerId());

    // We can only perform an action if we have our own unit selected already
    bool isPerformingAction = isOwnUnitSelected;

    if (wasOwnUnitClicked && playerContext.getCurrentAction() == PlayerAction::None)
    {
        // We are just clicking from one unit to another
        isPerformingAction = false;
    }

    if (isPerformingAction)
    {
        if (const auto interactionComponent =
                        clickedEntity->getComponent<InteractionComponent>(InteractionComponent::key))
        {
            interactionComponent->onTargeted(cmdInvoker, playerStore, playerContext);
        }
    }
    else
    {
        // Select the clicked entity
        WeakMutableEntityList entityAsList = { playerContext.weakEntityUnderMouse };
        selectEntities(entityAsList);
    }
}

void MousePicker::onTileClicked()
{
    // Inform the first entity of the input
    for (const auto& weakSelectedEntity : playerContext.weakSelectedEntities)
    {
        const auto& selectedEntity = weakSelectedEntity.lock();
        if (!selectedEntity)
        {
            // Selected entity no longer exists
            continue;
        }

        if (const auto& interactionComponent =
                        selectedEntity->getComponent<InteractionComponent>(InteractionComponent::key))
        {
            bool inputHandled = interactionComponent->onTileClicked(cmdInvoker, playerStore, playerContext);
            if (inputHandled)
            {
                break;
            }
        }
    }
}

void MousePicker::tryPlaceBuilding()
{
    const BuildingType buildingType = playerContext.getBuildingToPlace();
    const MapNode& pos = playerContext.tileUnderMouse;
    if (BuildingUtils::canPlaceBuilding(buildingType, pos, *world.getPassabilityMap()))
    {
        cmdInvoker.dispatchCommand(
                std::make_shared<PlaceBuildingCommand>(playerStore.getLocalPlayerId(), buildingType, pos));
        playerContext.setCurrentAction(PlayerAction::None);
    }
}

void MousePicker::processDragSelectArea()
{
    // Normalize the drag-select area
    const auto& dragSelect = playerContext.dragSelect;
    int startX = std::min(dragSelect.startX, dragSelect.endX);
    int startY = std::min(dragSelect.startY, dragSelect.endY);
    int endX = std::max(dragSelect.startX, dragSelect.endX);
    int endY = std::max(dragSelect.startY, dragSelect.endY);

    // Find the camera position, in pixels
    float cameraX_px = RenderUtils::cameraToPx_X(camera.getLeft());
    float cameraY_px = RenderUtils::cameraToPx_Y(camera.getTop());

    // Convert drag-select area to world units by reversing the camera transform
    float zoom = camera.getZoom();
    float startXWorld = (startX / zoom) + cameraX_px;
    float startYWorld = (startY / zoom) + cameraY_px;
    float endXWorld = (endX / zoom) + cameraX_px;
    float endYWorld = (endY / zoom) + cameraY_px;

    float width = endXWorld - startXWorld;
    float height = endYWorld - startYWorld;
    auto entitiesInArea = findEntitiesForDragSelect({ startXWorld, startYWorld, width, height });
    selectEntities(entitiesInArea);
}

void MousePicker::onHealthChanged(Entity* /*entity*/, int /*prevValue*/, int /*newValue*/)
{
    // Nothing to do
}

void MousePicker::onMaxHealthChanged(Entity* /*entity*/, int /*prevValue*/, int /*newValue*/)
{
    // Nothing to do
}

void MousePicker::onHealthDepleted(Entity* entity)
{
    if (entity->as<Unit>())
    {
        // Special case for Units: we listen to onUnitStateChanged instead
        return;
    }

    playerContext.deselectEntity(entity->getId());
}

void MousePicker::onUnitStateChanged(Unit* unit, const UnitState newState)
{
    // Special case for Units: don't deselect until we enter the Dying state.
    // This is because we still want to render an empty health bar if a Unit is in the MovingToDeath state.
    if (newState == UnitState::Dying)
    {
        playerContext.deselectEntity(unit->getId());
    }
}

}  // namespace Rival
