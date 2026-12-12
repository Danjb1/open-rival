#include "game/PlayerContext.h"

#include "entity/Building.h"

namespace Rival {

void DragSelect::reset()
{
    startX = -1;
    startY = -1;
    endX = -1;
    endY = -1;
}

bool DragSelect::isActive() const
{
    return startX >= 0;
}

bool DragSelect::isValid() const
{
    return isActive()                                       //
            && std::abs(endX - startX) > minDragSelectSize  //
            && std::abs(endY - startY) > minDragSelectSize;
}

void PlayerContext::setCurrentAction(PlayerAction newAction)
{
    currentAction = newAction;

    if (newAction != PlayerAction::DragSelect)
    {
        dragSelect.reset();
    }

    if (newAction != PlayerAction::PlaceBuilding)
    {
        buildingToPlace = BuildingType::Invalid;
    }
}

void PlayerContext::startBuildingPlacement(BuildingType buildingType)
{
    setCurrentAction(PlayerAction::PlaceBuilding);
    buildingToPlace = buildingType;
}

std::set<int> PlayerContext::getSelectedEntityIds() const
{
    std::set<int> entityIds;
    for (const auto& weakSelectedEntity : weakSelectedEntities)
    {
        if (const auto& selectedEntity = weakSelectedEntity.lock())
        {
            entityIds.insert(selectedEntity->getId());
        }
    }
    return entityIds;
}

std::vector<int> PlayerContext::getSelectedEntityIdsVector() const
{
    std::set<int> entityIdsSet = getSelectedEntityIds();
    std::vector<int> entityIdsVector(entityIdsSet.cbegin(), entityIdsSet.cend());
    return entityIdsVector;
}

void PlayerContext::deselectEntity(int entityId)
{
    for (auto it = weakSelectedEntities.cbegin(); it != weakSelectedEntities.cend(); ++it)
    {
        if (const auto& selectedEntity = it->lock())
        {
            if (selectedEntity->getId() == entityId)
            {
                weakSelectedEntities.erase(it);
                break;
            }
        }
    }

    // Cancel the attack action if we no longer have a selection
    if (weakSelectedEntities.size() == 0)
    {
        if (currentAction == PlayerAction::Attack)
        {
            currentAction = PlayerAction::None;
        }
    }
}

std::weak_ptr<Entity> PlayerContext::getFirstSelectedEntity() const
{
    if (weakSelectedEntities.empty())
    {
        return {};
    }
    return weakSelectedEntities[0];
}

bool PlayerContext::isBuildingSelected() const
{
    const auto selectedEntity = getFirstSelectedEntity().lock();
    return selectedEntity && selectedEntity->as<Building>();
}

}  // namespace Rival
