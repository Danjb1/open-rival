#include <catch2/catch_test_macros.hpp>

#include <cstddef>  // std::size_t
#include <memory>
#include <random>
#include <vector>

#include "application/Resources.h"
#include "commands/GameCommandFactory.h"
#include "commands/PlaceBuildingCommand.h"
#include "entity/Building.h"
#include "entity/EntityFactory.h"
#include "entity/components/OwnerComponent.h"
#include "game/BuildingUtils.h"
#include "game/PassabilityMap.h"
#include "game/World.h"
#include "gfx/Spritesheet.h"
#include "gfx/Texture.h"
#include "mocks/MockAudioSystem.h"

using namespace Rival;

namespace TestBuildingPlacement {

/** Resources containing a single building definition, used for all building types. */
class BuildingResources : public Resources
{
public:
    const BuildingDef* getBuildingDef(BuildingType) const override
    {
        return &buildingDef;
    }

    std::shared_ptr<const Spritesheet> getBuildingSpritesheet(BuildingType) const override
    {
        return spritesheet;
    }

private:
    BuildingDef buildingDef { "Test", 0, { { BuildingAnimationType::Built, Animation(0, 0) } }, {} };
    std::shared_ptr<const Spritesheet> spritesheet =
            std::make_shared<Spritesheet>(std::make_shared<Texture>(0, 64, 64), 32, 32, 0);
};

class TestCommandContext : public GameCommandContext
{
public:
    virtual ~TestCommandContext() = default;

    World& getWorld() override
    {
        return world;
    }

    const EntityFactory& getEntityFactory() const override
    {
        return *entityFactory;
    }

    World world { 20, 20, false };

private:
    BuildingResources res;
    MockAudioSystem audioSystem;
    std::shared_ptr<EntityFactory> entityFactory =
            std::make_shared<EntityFactory>(res, audioSystem, std::make_shared<std::mt19937>());
};

SCENARIO("Buildings can only be placed on clear tiles", "[building-placement]")
{
    PassabilityMap map(20, 20, TilePassability::Clear);
    const MapNode pos { 4, 4 };
    const BuildingFootprint footprint = BuildingUtils::getFootprint(BuildingType::Castle, pos);

    GIVEN("a clear area")
    {
        THEN("a building can be placed")
        {
            REQUIRE(BuildingUtils::canPlaceBuilding(BuildingType::Castle, pos, map));
        }
    }

    GIVEN("a single obstructed tile")
    {
        for (const MapNode& tile : { footprint.north, footprint.east, footprint.south, footprint.west })
        {
            map.setPassability(tile, TilePassability::GroundUnit);
            CHECK(!BuildingUtils::isTileClear(tile, map));
            CHECK(!BuildingUtils::canPlaceBuilding(BuildingType::Castle, pos, map));
            map.setPassability(tile, TilePassability::Clear);
        }
    }

    GIVEN("a flying unit")
    {
        map.setPassability(pos, TilePassability::FlyingUnit);

        THEN("a building can be placed underneath it")
        {
            REQUIRE(BuildingUtils::canPlaceBuilding(BuildingType::Castle, pos, map));
        }
    }

    GIVEN("a wall, with an obstruction to the north")
    {
        map.setPassability(footprint.north, TilePassability::Tree);

        THEN("the wall can be placed, since it only occupies 1 tile")
        {
            REQUIRE(BuildingUtils::canPlaceBuilding(BuildingType::Wall, pos, map));
        }
    }

    GIVEN("a position at the edge of the map")
    {
        THEN("a building that would extend outside the map cannot be placed")
        {
            REQUIRE(!BuildingUtils::canPlaceBuilding(BuildingType::Castle, { 4, 0 }, map));
            REQUIRE(!BuildingUtils::canPlaceBuilding(BuildingType::Castle, { 0, 4 }, map));
            REQUIRE(!BuildingUtils::canPlaceBuilding(BuildingType::Castle, { 19, 4 }, map));
            REQUIRE(!BuildingUtils::canPlaceBuilding(BuildingType::Castle, MapNode::Invalid, map));
        }
    }
}

SCENARIO("PlaceBuildingCommand should place a building", "[building-placement]")
{
    TestCommandContext context;
    const MapNode pos { 4, 4 };

    GIVEN("a command that has been serialized and deserialized")
    {
        std::vector<char> buffer;
        buffer.reserve(64);
        PlaceBuildingCommand(1, BuildingType::Fortress, pos).serialize(buffer);

        std::size_t offset = 0;
        const std::shared_ptr<GameCommand> command = GameCommandFactory().deserialize(buffer, offset);
        REQUIRE(command);
        REQUIRE(offset == buffer.size());

        WHEN("the command is executed")
        {
            command->execute(context);

            THEN("the building is added to the world")
            {
                const auto entities = context.world.getEntities();
                REQUIRE(entities.size() == 1);

                const Building* building = entities[0]->as<Building>();
                REQUIRE(building);
                REQUIRE(building->getBuildingType() == BuildingType::Fortress);
                REQUIRE(building->getPos() == pos);
                REQUIRE(building->getComponent<OwnerComponent>()->getPlayerId() == 1);
            }

            AND_WHEN("the command is executed again")
            {
                command->execute(context);

                THEN("nothing happens, since the tiles are now occupied")
                {
                    REQUIRE(context.world.getEntities().size() == 1);
                }
            }
        }
    }
}

}  // namespace TestBuildingPlacement
