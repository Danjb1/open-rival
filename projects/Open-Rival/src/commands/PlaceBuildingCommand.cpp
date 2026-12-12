#include "commands/PlaceBuildingCommand.h"

#include "entity/EntityFactory.h"
#include "game/BuildingUtils.h"
#include "game/World.h"
#include "utils/BufferUtils.h"

namespace Rival {

PlaceBuildingCommand::PlaceBuildingCommand(int playerId, BuildingType buildingType, MapNode pos)
    : GameCommand(GameCommandType::PlaceBuilding)
    , playerId(playerId)
    , buildingType(buildingType)
    , pos(pos)
{
}

void PlaceBuildingCommand::serialize(std::vector<char>& buffer) const
{
    GameCommand::serialize(buffer);

    BufferUtils::addToBuffer(buffer, playerId);
    BufferUtils::addToBuffer(buffer, buildingType);
    BufferUtils::addToBuffer(buffer, pos);
}

std::shared_ptr<PlaceBuildingCommand> PlaceBuildingCommand::deserialize(
        const std::vector<char>& buffer, std::size_t& offset)
{
    int playerId = 0;
    BufferUtils::readFromBuffer(buffer, offset, playerId);

    BuildingType buildingType = BuildingType::Invalid;
    BufferUtils::readFromBuffer(buffer, offset, buildingType);

    MapNode pos = MapNode::Invalid;
    BufferUtils::readFromBuffer(buffer, offset, pos);

    return std::make_shared<PlaceBuildingCommand>(playerId, buildingType, pos);
}

void PlaceBuildingCommand::execute(GameCommandContext& context)
{
    World& world = context.getWorld();

    // The tiles may have become obstructed since this command was issued
    if (!BuildingUtils::canPlaceBuilding(buildingType, pos, *world.getPassabilityMap()))
    {
        return;
    }

    world.addEntity(
            context.getEntityFactory().createBuilding(buildingType, playerId, defaultHitpoints, defaultSight), pos);
}

}  // namespace Rival
