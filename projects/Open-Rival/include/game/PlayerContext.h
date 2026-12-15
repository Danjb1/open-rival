#pragma once

#include <glm/vec2.hpp>

#include <cstdint>
#include <memory>
#include <set>
#include <vector>

#include "entity/Entity.h"
#include "game/BuildingType.h"
#include "game/MapUtils.h"
#include "utils/EntityUtils.h"

namespace Rival {

struct DragSelect
{
    /** Minimum size of one side of the drag-select area before it will be considered valid. */
    static constexpr int minDragSelectSize = 5;

    void reset();
    bool isActive() const;
    bool isValid() const;

    // Mouse positions during drag-select, in window co-ordinates
    int startX = -1;
    int startY = -1;
    int endX = -1;
    int endY = -1;
};

/** A non-instantaneous action that can be performed by a local player. */
enum class PlayerAction : std::uint8_t
{
    None,
    DragSelect,
    Attack,
    PlaceBuilding
};

/** Data relating to the current selection and actions of the local player. */
struct PlayerContext
{
    DragSelect dragSelect;
    MapNode tileUnderMouse { -1, -1 };
    /** Mouse position in the world, in pixels. */
    glm::vec2 mouseInWorldPx { 0.f, 0.f };
    std::weak_ptr<Entity> weakEntityUnderMouse;
    WeakMutableEntityList weakSelectedEntities;

    void setCurrentAction(PlayerAction newMode);
    PlayerAction getCurrentAction() const
    {
        return currentAction;
    }

    /** Enters building placement mode. */
    void startBuildingPlacement(BuildingType buildingType);

    /** Gets the type of building being placed, or `BuildingType::Invalid` if not in building placement mode. */
    BuildingType getBuildingToPlace() const
    {
        return buildingToPlace;
    }

    std::set<int> getSelectedEntityIds() const;
    std::vector<int> getSelectedEntityIdsVector() const;
    std::weak_ptr<Entity> getFirstSelectedEntity() const;
    /** Determines if a building is selected. Buildings can only be selected individually. */
    bool isBuildingSelected() const;
    void deselectEntity(int entityId);

private:
    PlayerAction currentAction = PlayerAction::None;
    BuildingType buildingToPlace = BuildingType::Invalid;
};

}  // namespace Rival
