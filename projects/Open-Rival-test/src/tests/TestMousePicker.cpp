#include <catch2/catch_test_macros.hpp>

#include <memory>
#include <unordered_map>

#include "commands/GameCommand.h"
#include "entity/Building.h"
#include "entity/Unit.h"
#include "entity/components/BuildingInteractionComponent.h"
#include "entity/components/HitboxComponent.h"
#include "entity/components/OwnerComponent.h"
#include "game/MousePicker.h"
#include "game/PlayerContext.h"
#include "game/PlayerState.h"
#include "game/World.h"
#include "gfx/Camera.h"
#include "gfx/RenderUtils.h"
#include "input/Input.h"
#include "ui/Cursor.h"
#include "utils/EntityTestUtils.h"
#include "utils/Rect.h"

using namespace Rival;

namespace TestMousePicker {

// TODO: Move this somewhere common
class DummyPlayerStore : public PlayerStore
{
private:
    std::unordered_map<int, PlayerState>& playerStates;

public:
    DummyPlayerStore(std::unordered_map<int, PlayerState>& playerStates)
        : playerStates(playerStates)
    {
    }

    int getNumPlayers() const override
    {
        return 1;
    }

    int getLocalPlayerId() const override
    {
        return 0;
    }

    PlayerState& getLocalPlayerState() const override
    {
        auto result = playerStates.find(0);
        if (result == playerStates.end())
        {
            throw std::runtime_error("No local player state found!");
        }

        return result->second;
    }

    PlayerState* getPlayerState(int /*playerId*/) const override
    {
        return nullptr;
    }

    bool isLocalPlayer(int playerId) const override
    {
        return playerId == 0;
    }

    bool isSameTeam(int playerId) const override
    {
        return playerId == 0;
    }
};

// TODO: Move this somewhere common
class DummyGameCommandInvoker : public GameCommandInvoker
{
public:
    void dispatchCommand(std::shared_ptr<GameCommand>) override {}
};

/** Remembers the last command that was dispatched. */
class RecordingGameCommandInvoker : public GameCommandInvoker
{
public:
    virtual ~RecordingGameCommandInvoker() = default;

    void dispatchCommand(std::shared_ptr<GameCommand> command) override
    {
        lastCommand = command;
    }

    std::shared_ptr<GameCommand> lastCommand;
};

const int viewportWidth = 800;
const int viewportHeight = 600;
const float aspectRatio = static_cast<float>(viewportWidth) / viewportHeight;
Rect viewport(0, 0, viewportWidth, viewportHeight);
std::unordered_map<int, PlayerState> playerStates;
DummyPlayerStore playerStore(playerStates);
DummyGameCommandInvoker cmdInvoker;

// NOTE: Any state that is modified by the tests (e.g. the World, PlayerContext and Input) should be created within each
// test, since Catch2 may run the tests in any order, and re-runs each SCENARIO from the start for every section.

/** Simulates the mouse moving to the given position (relative to the window, in pixels). */
void setMousePos(Input& input, int x, int y)
{
    input.onMouseMoveEvent(MouseMoveEvent({ x, y }));
}

/**
 * These tests can be a little difficult to understand.
 *
 * The easiest way to debug them may be to reproduce the environment from the
 * test in the real game, and print the mouse position each frame:
 *
 *     std::cout << mouseX << ", " << mouseY << " -> " << tile.first << ", " << tile.second << "\n";
 *
 * That way, you can literally see the rendered scene, so it is easy to figure
 * out what the mouse picker *should* be calculating.
 *
 * Alternatively, mouse positions can be plotted using `tile_grid.psd`.
 */
SCENARIO("Mouse picker should determine the tile under the mouse", "[mouse-picker]")
{
    World world(50, 50, false);
    PlayerContext playerContext;
    Input input;

    // Create a pixel-perfect Camera
    float width = RenderUtils::pxToCamera_X(static_cast<float>(viewportWidth));
    Camera camera(0.0f, 0.0f, width, width / aspectRatio, world);

    GIVEN("the mouse is outside the viewport")
    {
        MousePicker mousePicker(camera, viewport, world, playerContext, playerStore, cmdInvoker, input);

        REQUIRE(playerContext.tileUnderMouse.x == -1);
        REQUIRE(playerContext.tileUnderMouse.y == -1);

        setMousePos(input, viewportWidth + 10, viewportHeight + 10);

        WHEN("getting the tile under the mouse")
        {
            mousePicker.handleMouse();
            int tileX = playerContext.tileUnderMouse.x;
            int tileY = playerContext.tileUnderMouse.y;

            THEN("the previous tile co-ordinates are returned")
            {
                REQUIRE(tileX == -1);
                REQUIRE(tileY == -1);
            }
        }
    }

    GIVEN("the mouse is in the centre of the screen")
    {
        MousePicker mousePicker(camera, viewport, world, playerContext, playerStore, cmdInvoker, input);
        setMousePos(input, viewportWidth / 2, viewportHeight / 2);

        AND_GIVEN("the camera is zoomed in at the centre of the map")
        {
            camera.centreOnTile(25, 25);
            camera.applyZoom(0.5f);
            mousePicker.handleMouse();

            WHEN("getting the tile under the mouse")
            {
                int tileX = playerContext.tileUnderMouse.x;
                int tileY = playerContext.tileUnderMouse.y;

                THEN("the correct tile co-ordinates are returned")
                {
                    REQUIRE(tileX == 25);
                    REQUIRE(tileY == 25);
                }
            }
        }

        AND_GIVEN("the camera is zoomed out at the centre of the map")
        {
            camera.centreOnTile(25, 25);
            camera.applyZoom(-0.5f);
            mousePicker.handleMouse();

            WHEN("getting the tile under the mouse")
            {
                int tileX = playerContext.tileUnderMouse.x;
                int tileY = playerContext.tileUnderMouse.y;

                THEN("the correct tile co-ordinates are returned")
                {
                    REQUIRE(tileX == 25);
                    REQUIRE(tileY == 25);
                }
            }
        }
    }

    GIVEN("the mouse is at the far corner of the map")
    {
        camera.centreOnTile(50, 50);
        MousePicker mousePicker(camera, viewport, world, playerContext, playerStore, cmdInvoker, input);
        setMousePos(input, viewportWidth - 1, viewportHeight - 1);
        mousePicker.handleMouse();

        WHEN("getting the tile under the mouse")
        {
            int tileX = playerContext.tileUnderMouse.x;
            int tileY = playerContext.tileUnderMouse.y;

            THEN("the correct tile co-ordinates are returned")
            {
                REQUIRE(tileX == 49);
                REQUIRE(tileY == 49);
            }
        }
    }

    ///////////////////////////////////////////////////////////////////////////
    // Even-column tile
    ///////////////////////////////////////////////////////////////////////////

    GIVEN("the mouse is in the top-left quadrant of an even-column tile")
    {
        MousePicker mousePicker(camera, viewport, world, playerContext, playerStore, cmdInvoker, input);
        // Due to the way tiles overlap, the point at
        //  (tileWidthPx * 1.5f, tileHeightPx * 2.5f)
        // should be the centre of tile (2, 2).
        setMousePos(input,
                static_cast<int>(RenderUtils::tileWidthPx * 1.45f),
                static_cast<int>(RenderUtils::tileHeightPx * 2.45f));

        WHEN("getting the tile under the mouse")
        {
            mousePicker.handleMouse();
            int tileX = playerContext.tileUnderMouse.x;
            int tileY = playerContext.tileUnderMouse.y;

            THEN("the correct tile co-ordinates are returned")
            {
                REQUIRE(tileX == 2);
                REQUIRE(tileY == 2);
            }
        }
    }

    GIVEN("the mouse is in the top-right quadrant of an even-column tile")
    {
        MousePicker mousePicker(camera, viewport, world, playerContext, playerStore, cmdInvoker, input);
        setMousePos(input,
                static_cast<int>(1.55f * RenderUtils::tileWidthPx),
                static_cast<int>(2.45f * RenderUtils::tileHeightPx));

        WHEN("getting the tile under the mouse")
        {
            mousePicker.handleMouse();
            int tileX = playerContext.tileUnderMouse.x;
            int tileY = playerContext.tileUnderMouse.y;

            THEN("the correct tile co-ordinates are returned")
            {
                REQUIRE(tileX == 2);
                REQUIRE(tileY == 2);
            }
        }
    }

    GIVEN("the mouse is in the bottom-left quadrant of an even-column tile")
    {
        MousePicker mousePicker(camera, viewport, world, playerContext, playerStore, cmdInvoker, input);
        setMousePos(input,
                static_cast<int>(1.45f * RenderUtils::tileWidthPx),
                static_cast<int>(2.55f * RenderUtils::tileHeightPx));

        WHEN("getting the tile under the mouse")
        {
            mousePicker.handleMouse();
            int tileX = playerContext.tileUnderMouse.x;
            int tileY = playerContext.tileUnderMouse.y;

            THEN("the correct tile co-ordinates are returned")
            {
                REQUIRE(tileX == 2);
                REQUIRE(tileY == 2);
            }
        }
    }

    GIVEN("the mouse is in the bottom-right quadrant of an even-column tile")
    {
        MousePicker mousePicker(camera, viewport, world, playerContext, playerStore, cmdInvoker, input);
        setMousePos(input,
                static_cast<int>(1.55f * RenderUtils::tileWidthPx),
                static_cast<int>(2.55f * RenderUtils::tileHeightPx));

        WHEN("getting the tile under the mouse")
        {
            mousePicker.handleMouse();
            int tileX = playerContext.tileUnderMouse.x;
            int tileY = playerContext.tileUnderMouse.y;

            THEN("the correct tile co-ordinates are returned")
            {
                REQUIRE(tileX == 2);
                REQUIRE(tileY == 2);
            }
        }
    }

    ///////////////////////////////////////////////////////////////////////////
    // Odd-column tile
    ///////////////////////////////////////////////////////////////////////////

    GIVEN("the mouse is in the top-left quadrant of an odd-column tile")
    {
        MousePicker mousePicker(camera, viewport, world, playerContext, playerStore, cmdInvoker, input);
        // Due to the way tiles overlap, the point at
        //  (tileWidthPx * 1.0f, tileHeightPx * 2.0f)
        // should be the centre of tile (1, 1).
        setMousePos(input,
                static_cast<int>(0.95f * RenderUtils::tileWidthPx),
                static_cast<int>(1.95f * RenderUtils::tileHeightPx));

        WHEN("getting the tile under the mouse")
        {
            mousePicker.handleMouse();
            int tileX = playerContext.tileUnderMouse.x;
            int tileY = playerContext.tileUnderMouse.y;

            THEN("the correct tile co-ordinates are returned")
            {
                REQUIRE(tileX == 1);
                REQUIRE(tileY == 1);
            }
        }
    }

    GIVEN("the mouse is in the top-right quadrant of an odd-column tile")
    {
        MousePicker mousePicker(camera, viewport, world, playerContext, playerStore, cmdInvoker, input);
        setMousePos(input,
                static_cast<int>(1.05f * RenderUtils::tileWidthPx),
                static_cast<int>(1.95f * RenderUtils::tileHeightPx));

        WHEN("getting the tile under the mouse")
        {
            mousePicker.handleMouse();
            int tileX = playerContext.tileUnderMouse.x;
            int tileY = playerContext.tileUnderMouse.y;

            THEN("the correct tile co-ordinates are returned")
            {
                REQUIRE(tileX == 1);
                REQUIRE(tileY == 1);
            }
        }
    }

    GIVEN("the mouse is in the bottom-left quadrant of an odd-column tile")
    {
        MousePicker mousePicker(camera, viewport, world, playerContext, playerStore, cmdInvoker, input);
        setMousePos(input,
                static_cast<int>(0.95f * RenderUtils::tileWidthPx),
                static_cast<int>(2.05f * RenderUtils::tileHeightPx));

        WHEN("getting the tile under the mouse")
        {
            mousePicker.handleMouse();
            int tileX = playerContext.tileUnderMouse.x;
            int tileY = playerContext.tileUnderMouse.y;

            THEN("the correct tile co-ordinates are returned")
            {
                REQUIRE(tileX == 1);
                REQUIRE(tileY == 1);
            }
        }
    }

    GIVEN("the mouse is in the bottom-right quadrant of an odd-column tile")
    {
        MousePicker mousePicker(camera, viewport, world, playerContext, playerStore, cmdInvoker, input);
        setMousePos(input,
                static_cast<int>(1.05f * RenderUtils::tileWidthPx),
                static_cast<int>(2.05f * RenderUtils::tileHeightPx));

        WHEN("getting the tile under the mouse")
        {
            mousePicker.handleMouse();
            int tileX = playerContext.tileUnderMouse.x;
            int tileY = playerContext.tileUnderMouse.y;

            THEN("the correct tile co-ordinates are returned")
            {
                REQUIRE(tileX == 1);
                REQUIRE(tileY == 1);
            }
        }
    }
}

SCENARIO("Mouse picker should detect units under the mouse", "[mouse-picker]")
{
    // Create the world fresh each time so that no entities are lingering from previous tests
    World cleanWorld(50, 50, false);
    PlayerContext playerContext;
    Input input;

    // Add a Unit with a HitboxComponent
    std::shared_ptr<Unit> e = EntityTestUtils::makeUnit();
    e->attach(std::make_shared<HitboxComponent>(40, 40));
    cleanWorld.addEntity(e, 4, 4);

    // Create a pixel-perfect Camera
    float width = RenderUtils::pxToCamera_X(static_cast<float>(viewportWidth));
    Camera camera(0.0f, 0.0f, width, width / aspectRatio, cleanWorld);

    GIVEN("the mouse is not over a unit")
    {
        MousePicker mousePicker(camera, viewport, cleanWorld, playerContext, playerStore, cmdInvoker, input);
        setMousePos(input, 0, 0);

        WHEN("getting the entity under the mouse")
        {
            mousePicker.handleMouse();
            std::shared_ptr<Entity> entity = playerContext.weakEntityUnderMouse.lock();

            THEN("no entity is returned")
            {
                REQUIRE(!entity);
            }
        }
    }
    GIVEN("the mouse is over a unit")
    {
        MousePicker mousePicker(camera, viewport, cleanWorld, playerContext, playerStore, cmdInvoker, input);
        setMousePos(input,
                static_cast<int>(RenderUtils::tileWidthPx * 2.5f),
                static_cast<int>(RenderUtils::tileHeightPx * 4.5f));

        WHEN("getting the entity under the mouse")
        {
            mousePicker.handleMouse();
            std::shared_ptr<Entity> entity = playerContext.weakEntityUnderMouse.lock();

            THEN("the correct entity is returned")
            {
                REQUIRE(entity);
                REQUIRE(entity->getId() == 0);
            }
        }
    }
}

SCENARIO("Clicking an enemy building attacks it", "[mouse-picker]")
{
    World world(50, 50, false);
    PlayerContext playerContext;
    Input input;
    RecordingGameCommandInvoker recordingInvoker;

    float width = RenderUtils::pxToCamera_X(static_cast<float>(viewportWidth));
    Camera camera(0.0f, 0.0f, width, width / aspectRatio, world);
    MousePicker mousePicker(camera, viewport, world, playerContext, playerStore, recordingInvoker, input);

    GIVEN("a selected unit and an enemy building")
    {
        std::shared_ptr<Unit> unit = EntityTestUtils::makeUnit();
        world.addEntity(unit, 10, 10);
        playerContext.weakSelectedEntities = { unit };

        auto building = std::make_shared<Building>(BuildingType::Castle, "Castle");
        building->attach(std::make_shared<OwnerComponent>(1));
        building->attach(std::make_shared<BuildingInteractionComponent>(nullptr, nullptr));
        world.addEntity(building, 4, 4);

        WHEN("the building is clicked")
        {
            setMousePos(input,
                    static_cast<int>(RenderUtils::tileWidthPx * 2.5f),
                    static_cast<int>(RenderUtils::tileHeightPx * 4.5f));
            mousePicker.handleMouse();
            mousePicker.mouseUp(MouseButton::Left);

            THEN("an attack command is issued")
            {
                REQUIRE(recordingInvoker.lastCommand);
                REQUIRE(recordingInvoker.lastCommand->getType() == GameCommandType::Attack);
            }
        }
    }
}

SCENARIO("Buildings cannot be ordered to attack", "[mouse-picker]")
{
    World world(50, 50, false);
    PlayerContext playerContext;
    Input input;
    RecordingGameCommandInvoker recordingInvoker;

    float width = RenderUtils::pxToCamera_X(static_cast<float>(viewportWidth));
    Camera camera(0.0f, 0.0f, width, width / aspectRatio, world);
    MousePicker mousePicker(camera, viewport, world, playerContext, playerStore, recordingInvoker, input);

    GIVEN("a selected building, with the mouse over an enemy building")
    {
        auto ownBuilding = std::make_shared<Building>(BuildingType::Castle, "Castle");
        ownBuilding->attach(std::make_shared<OwnerComponent>(0));
        ownBuilding->attach(std::make_shared<BuildingInteractionComponent>(nullptr, nullptr));
        world.addEntity(ownBuilding, 10, 10);
        playerContext.weakSelectedEntities = { ownBuilding };

        auto enemyBuilding = std::make_shared<Building>(BuildingType::Castle, "Castle");
        enemyBuilding->attach(std::make_shared<OwnerComponent>(1));
        enemyBuilding->attach(std::make_shared<BuildingInteractionComponent>(nullptr, nullptr));
        world.addEntity(enemyBuilding, 4, 4);

        setMousePos(input,
                static_cast<int>(RenderUtils::tileWidthPx * 2.5f),
                static_cast<int>(RenderUtils::tileHeightPx * 4.5f));
        mousePicker.handleMouse();

        THEN("the attack cursor is not shown")
        {
            REQUIRE(Cursor::getCurrentCursor(playerStore, playerContext) == Cursor::select);
        }

        WHEN("the enemy building is clicked")
        {
            mousePicker.mouseUp(MouseButton::Left);

            THEN("it is selected, and no command is issued")
            {
                REQUIRE(!recordingInvoker.lastCommand);
                REQUIRE(playerContext.getFirstSelectedEntity().lock() == enemyBuilding);
            }
        }
    }
}

SCENARIO("Mouse picker should handle building placement", "[mouse-picker]")
{
    World world(50, 50, false);
    PlayerContext playerContext;
    Input input;
    RecordingGameCommandInvoker recordingInvoker;

    float width = RenderUtils::pxToCamera_X(static_cast<float>(viewportWidth));
    Camera camera(0.0f, 0.0f, width, width / aspectRatio, world);
    MousePicker mousePicker(camera, viewport, world, playerContext, playerStore, recordingInvoker, input);

    GIVEN("a building is being placed, with the mouse over tile (4, 4)")
    {
        std::shared_ptr<Unit> selectedUnit = EntityTestUtils::makeUnit();
        world.addEntity(selectedUnit, 10, 10);
        playerContext.weakSelectedEntities = { selectedUnit };

        playerContext.startBuildingPlacement(BuildingType::Castle);
        setMousePos(input,
                static_cast<int>(RenderUtils::tileWidthPx * 2.5f),
                static_cast<int>(RenderUtils::tileHeightPx * 4.5f));
        mousePicker.handleMouse();

        WHEN("left-clicking while the tiles are clear")
        {
            mousePicker.mouseDown(MouseButton::Left);
            mousePicker.mouseUp(MouseButton::Left);

            THEN("a command is issued, and placement ends")
            {
                REQUIRE(recordingInvoker.lastCommand);
                REQUIRE(recordingInvoker.lastCommand->getType() == GameCommandType::PlaceBuilding);
                REQUIRE(playerContext.getCurrentAction() == PlayerAction::None);
                REQUIRE(playerContext.getBuildingToPlace() == BuildingType::Invalid);
            }
        }

        WHEN("left-clicking while a tile is obstructed")
        {
            world.getPassabilityMap()->setPassability({ 4, 3 }, TilePassability::Tree);
            mousePicker.mouseDown(MouseButton::Left);
            mousePicker.mouseUp(MouseButton::Left);

            THEN("no command is issued, and placement continues")
            {
                REQUIRE(!recordingInvoker.lastCommand);
                REQUIRE(playerContext.getCurrentAction() == PlayerAction::PlaceBuilding);
            }
        }

        WHEN("right-clicking")
        {
            mousePicker.mouseUp(MouseButton::Right);

            THEN("placement ends, and the selection is unchanged")
            {
                REQUIRE(playerContext.getCurrentAction() == PlayerAction::None);
                REQUIRE(playerContext.getBuildingToPlace() == BuildingType::Invalid);
                REQUIRE(playerContext.getFirstSelectedEntity().lock() == selectedUnit);
            }
        }
    }
}

}  // namespace TestMousePicker
