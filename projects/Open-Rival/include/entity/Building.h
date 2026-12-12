#pragma once

#include <string>
#include <utility>

#include "entity/Entity.h"
#include "game/BuildingType.h"

namespace Rival {

/** A Building that can be added to the world. */
class Building : public Entity
{
public:
    static constexpr EntityType staticEntityType = EntityType::Building;

public:
    Building(BuildingType type, std::string name)
        : Entity(staticEntityType, /* isBig = */ !isWall(type))
        , type(type)
        , name(std::move(name))
    {
    }

    std::string getName() const override;
    std::string getDebugName() const override;

    BuildingType getBuildingType() const
    {
        return type;
    }

    bool isWall() const;

private:
    static bool isWall(BuildingType type);

private:
    BuildingType type;
    std::string name;
};

}  // namespace Rival
