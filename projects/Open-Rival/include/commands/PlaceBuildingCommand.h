#pragma once

#include <cstddef>  // std::size_t
#include <memory>
#include <vector>

#include "commands/GameCommand.h"
#include "game/BuildingType.h"
#include "game/MapUtils.h"

namespace Rival {

/** Command that places a new building, if the tiles are clear. */
class PlaceBuildingCommand : public GameCommand
{
public:
    PlaceBuildingCommand(int playerId, BuildingType buildingType, MapNode pos);

    void serialize(std::vector<char>& buffer) const override;
    static std::shared_ptr<PlaceBuildingCommand> deserialize(const std::vector<char>& buffer, std::size_t& offset);

    // Begin GameCommand override
    void execute(GameCommandContext& context) override;
    // End GameCommand override

private:
    // TMP: These should come from the scenario's building defaults
    static constexpr int defaultHitpoints = 900;
    static constexpr int defaultSight = 6;

    int playerId;
    BuildingType buildingType;
    MapNode pos;
};

}  // namespace Rival
