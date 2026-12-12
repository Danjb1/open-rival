#include "game/GameState.h"

#include <magic_enum/magic_enum.hpp>

#include <algorithm>  // std::max
#include <cmath>      // std::lround
#include <map>        // std::cend
#include <stdexcept>
#include <string>
#include <utility>  // std::move

#include "application/Application.h"
#include "entity/components/HealthComponent.h"  // TMP
#include "entity/components/OwnerComponent.h"
#include "game/Race.h"
#include "gfx/Image.h"
#include "gfx/Palette.h"
#include "gfx/RenderUtils.h"
#include "gfx/Spritesheet.h"
#include "net/Connection.h"
#include "net/packet-handlers/GameCommandPacketHandler.h"
#include "net/packet-handlers/PacketHandler.h"
#include "net/packets/GameCommandPacket.h"
#include "utils/LogUtils.h"
#include "utils/MouseUtils.h"
#include "utils/TimeUtils.h"

namespace Rival {

GameState::GameState(Application& app,
        std::unique_ptr<World> scenarioToMove,
        std::unordered_map<int, PlayerState> playerStates,
        std::unordered_map<int, ClientInfo> clients,
        int localPlayerId,
        std::shared_ptr<std::mt19937> randomizer,
        std::shared_ptr<const EntityFactory> entityFactory)
    : State(app)
    , localPlayerId(localPlayerId)
    , clients(std::move(clients))
    , playerStates(std::move(playerStates))
    , world(std::move(scenarioToMove))
    , randomizer(std::move(randomizer))
    , entityFactory(std::move(entityFactory))
    , uiScale(app.getUIScale())
    , viewport(calculateViewport())
    , camera(0.0f,
              0.0f,
              RenderUtils::pxToCamera_X(static_cast<float>(viewport.width)),
              RenderUtils::pxToCamera_Y(static_cast<float>(viewport.height)),
              *world)
    , playerContext()
    , gameInterface(res, *this, playerContext)
    , mousePicker(std::make_shared<MousePicker>(camera, viewport, *world, playerContext, *this, *this, app.getInput()))
{
    // Register PacketHandlers
    packetHandlers.insert({ PacketType::GameCommand, std::make_unique<GameCommandPacketHandler>() });
}

void GameState::onLoad()
{
    app.getRenderer()->onEnterGame(this);
    app.getAudioSystem().playMidi(res.getMidi(0));
}

void GameState::update(int delta)
{
    updateGame(delta);

    std::vector<std::string> waitingForPlayerNames;
    if (isWaitingForPlayers())
    {
        for (const ClientInfo& client : getNotReadyClients())
        {
            waitingForPlayerNames.push_back(client.getName());
        }
    }
    gameInterface.update(getUISize(), waitingForPlayerNames);
}

void GameState::onWindowResized()
{
    viewport = calculateViewport();
    camera.setDefaultSize(RenderUtils::pxToCamera_X(static_cast<float>(viewport.width)),
            RenderUtils::pxToCamera_Y(static_cast<float>(viewport.height)));
    gameInterface.layout(getUISize());
}

Rect GameState::calculateViewport() const
{
    // The game fills whatever space is left above the UI
    const int uiHeightPx = static_cast<int>(std::lround(GameInterface::uiHeight * uiScale));
    const int viewportHeight = std::max(0, window->getHeight() - uiHeightPx);
    return { 0, 0, window->getWidth(), viewportHeight };
}

glm::ivec2 GameState::getUISize() const
{
    return { static_cast<int>(std::lround(window->getWidth() / uiScale)),
        static_cast<int>(std::lround(window->getHeight() / uiScale)) };
}

void GameState::updateGame(int delta)
{
    pollNetwork();
    if (!isTickReady())
    {
        bIsWaitingForPlayers = true;
        return;
    }

    bIsWaitingForPlayers = false;
    world->addPendingEntities();
    earlyUpdateEntities();
    respondToInput();
    sendOutgoingCommands();
    updateEntities(delta);
    processCommands();
    ++currentTick;
}

bool GameState::isTickReady() const
{
    if (!isNetGame())
    {
        return true;
    }

    if (currentTick < TimeUtils::netCommandDelay)
    {
        // No commands should be scheduled before this time
        return true;
    }

    const auto iter = clientsReady.find(currentTick);
    if (iter == clientsReady.cend())
    {
        // No clients are ready! We can still process the next tick if we are the only player (unlikely for a net game,
        // but technically possible).
        return clients.empty();
    }

    const std::unordered_set<int>& clientsReadyForTick = iter->second;
    const std::size_t numClientsReady = clientsReadyForTick.size();

    return numClientsReady == clients.size();
}

void GameState::pollNetwork()
{
    if (!isNetGame())
    {
        return;
    }

    const auto& receivedPackets = app.getConnection()->getReceivedPackets();
    for (auto& packet : receivedPackets)
    {
        const auto iter = packetHandlers.find(packet->getType());
        if (iter == packetHandlers.cend())
        {
            LOG_WARN("Received unexpected packet of type {}", magic_enum::enum_name(packet->getType()));
            continue;
        }

        iter->second->onPacketReceived(packet, *this);
    }
}

void GameState::earlyUpdateEntities() const
{
    world->forEachMutableEntity([](const auto& entity) { entity->earlyUpdate(); });
}

void GameState::respondToInput()
{
    mousePicker->handleMouse();

    // Move camera
    if (playerInput.lastDirectionX == Direction::Decreasing)
    {
        camera.translate(-0.5f, 0.f);
    }
    else if (playerInput.lastDirectionX == Direction::Increasing)
    {
        camera.translate(0.5f, 0.f);
    }
    if (playerInput.lastDirectionY == Direction::Decreasing)
    {
        camera.translate(0.f, -0.35f);
    }
    else if (playerInput.lastDirectionY == Direction::Increasing)
    {
        camera.translate(0.f, 0.35f);
    }
}

void GameState::sendOutgoingCommands()
{
    if (!isNetGame())
    {
        return;
    }

    if (!app.getConnection()->isOpen())
    {
        // Don't try to send commands if the connection is closed.
        // Later, we could display a message and/or try to reconnect.
        return;
    }

    // Send all commands for this tick to the server
    auto packet = std::make_shared<GameCommandPacket>(outgoingCommands, currentTick + TimeUtils::netCommandDelay);
    app.getConnection()->send(packet);
    outgoingCommands.clear();
}

void GameState::updateEntities(int delta) const
{
    std::vector<std::shared_ptr<Entity>> deletedEntities;

    // Update entities and check for deletions
    world->forEachMutableEntity([&](const auto& entity) {
        entity->update(delta);
        if (entity->isDeleted())
        {
            deletedEntities.push_back(entity);
        }
    });

    // Remove deleted Entities
    for (const auto& e : deletedEntities)
    {
        world->removeEntity(e);
        e->removedFromWorld();
        e->destroy();
    }
}

void GameState::render(const FrameTiming& frameTiming)
{
    Renderer* renderer = app.getRenderer();
    renderer->renderGame(gameInterface.getUIRoot(), frameTiming);
}

void GameState::onKeyEvent(const KeyEvent& evt)
{
    if (evt.isPress)
    {
        switch (evt.key)
        {
        case KeyCode::Up:
            playerInput.lastDirectionY = Direction::Decreasing;
            break;

        case KeyCode::Down:
            playerInput.lastDirectionY = Direction::Increasing;
            break;

        case KeyCode::Left:
            playerInput.lastDirectionX = Direction::Decreasing;
            break;

        case KeyCode::Right:
            playerInput.lastDirectionX = Direction::Increasing;
            break;

        case KeyCode::Delete: {
            // TMP: Kill selected unit
            auto weakSelectedEntity = playerContext.getFirstSelectedEntity();
            if (auto selectedEntity = weakSelectedEntity.lock())
            {
                if (HealthComponent* health = selectedEntity->getComponent<HealthComponent>())
                {
                    health->addHealth(-9999);
                }
            }
            break;
        }

        default:
            break;
        }
    }
    else
    {
        const Input& input = app.getInput();

        switch (evt.key)
        {
        case KeyCode::Up:
            playerInput.lastDirectionY = input.isKeyPressed(KeyCode::Down) ? Direction::Increasing : Direction::None;
            break;

        case KeyCode::Down:
            playerInput.lastDirectionY = input.isKeyPressed(KeyCode::Up) ? Direction::Decreasing : Direction::None;
            break;

        case KeyCode::Left:
            playerInput.lastDirectionX = input.isKeyPressed(KeyCode::Right) ? Direction::Increasing : Direction::None;
            break;

        case KeyCode::Right:
            playerInput.lastDirectionX = input.isKeyPressed(KeyCode::Left) ? Direction::Decreasing : Direction::None;
            break;

        case KeyCode::A:
            requestAttackMode();
            break;

        default:
            break;
        }
    }
}

void GameState::requestAttackMode()
{
    std::shared_ptr<Entity> selectedEntity = playerContext.getFirstSelectedEntity().lock();
    const auto selectedOwnerComp = selectedEntity ? selectedEntity->getComponent<OwnerComponent>() : nullptr;
    const bool isOwnUnitSelected =
            selectedOwnerComp && isLocalPlayer(selectedOwnerComp->getPlayerId()) && !playerContext.isBuildingSelected();
    if (isOwnUnitSelected)
    {
        playerContext.setCurrentAction(PlayerAction::Attack);
    }
}

void GameState::onMouseButtonEvent(const MouseButtonEvent& evt)
{
    if (evt.isPress)
    {
        mousePicker->mouseDown(evt.button);
    }
    else
    {
        mousePicker->mouseUp(evt.button);
    }
}

void GameState::onMouseWheelEvent(const MouseWheelEvent& evt)
{
    // Get the mouse position relative to the window, in pixels
    const glm::ivec2 mouseInViewport = app.getInput().getMousePosition();
    const int mouseInViewportX = mouseInViewport.x;
    const int mouseInViewportY = mouseInViewport.y;

    // Abort if the mouse is outside the viewport
    if (!viewport.contains(mouseInViewportX, mouseInViewportY))
    {
        return;
    }

    // Check if any scrolling took place
    const int scrollDelta = evt.delta;
    if (scrollDelta == 0)
    {
        return;
    }

    // Find the mouse position in scaled pixels before the zoom
    float cameraX_px = RenderUtils::cameraToPx_X(camera.getLeft());
    float cameraY_px = RenderUtils::cameraToPx_Y(camera.getTop());
    const float zoomBefore = camera.getZoom();
    const float mouseXBefore = cameraX_px + (mouseInViewportX / zoomBefore);
    const float mouseYBefore = cameraY_px + (mouseInViewportY / zoomBefore);

    // Zoom
    camera.applyZoom(static_cast<float>(scrollDelta));

    // If the zoom level hasn't changed, there is no need to translate the camera
    const float zoomAfter = camera.getZoom();
    if (zoomBefore == zoomAfter)
    {
        return;
    }

    // Find the mouse position in scaled pixels after the zoom
    cameraX_px = RenderUtils::cameraToPx_X(camera.getLeft());
    cameraY_px = RenderUtils::cameraToPx_Y(camera.getTop());
    float mouseXAfter = cameraX_px + (mouseInViewportX / zoomAfter);
    float mouseYAfter = cameraY_px + (mouseInViewportY / zoomAfter);

    // Determine how much the mouse has moved in scaled pixels
    const float mouseDx = mouseXBefore - mouseXAfter;
    const float mouseDy = mouseYBefore - mouseYAfter;

    // Convert back to camera co-ordinates
    const float mouseDxCamera = RenderUtils::pxToCamera_X(mouseDx);
    const float mouseDyCamera = RenderUtils::pxToCamera_Y(mouseDy);

    // Translate the camera to keep the mouse at the same world co-ordinates
    camera.translate(mouseDxCamera, mouseDyCamera);
}

World& GameState::getWorld()
{
    return *world;
}

const EntityFactory& GameState::getEntityFactory() const
{
    return *entityFactory;
}

int GameState::getLocalPlayerId() const
{
    return localPlayerId;
}

const PlayerState& GameState::getLocalPlayerState() const
{
    const auto result = playerStates.find(localPlayerId);
    if (result == playerStates.cend())
    {
        throw std::runtime_error("No local player state found!");
    }

    return result->second;
}

const PlayerState* GameState::getPlayerState(int playerId) const
{
    const auto result = playerStates.find(playerId);
    return result == playerStates.cend() ? nullptr : &result->second;
}

bool GameState::isLocalPlayer(int playerId) const
{
    return playerId == localPlayerId;
}

bool GameState::isSameTeam(int playerId) const
{
    // TODO: Support teams
    return playerId == localPlayerId;
}

void GameState::dispatchCommand(std::shared_ptr<GameCommand> command)
{
    if (!command)
    {
        LOG_WARN("Tried to dispatch invalid command");
        return;
    }

    // In multiplayer, schedule commands for 'n' ticks in the future
    int relevantTick = isNetGame() ? currentTick + TimeUtils::netCommandDelay : currentTick;
    scheduleCommand(command, relevantTick);

    // Queue commands to be sent over the network
    if (isNetGame())
    {
        outgoingCommands.push_back(command);
    }
}

void GameState::scheduleCommand(std::shared_ptr<GameCommand> command, int tick)
{
    const auto findResult = pendingCommands.find(tick);
    if (findResult == pendingCommands.cend())
    {
        // No commands are scheduled for this tick yet
        pendingCommands.insert({ tick, { command } });
    }
    else
    {
        // Add our command to the commands already scheduled for this tick
        std::vector<std::shared_ptr<GameCommand>>& commandsDue = findResult->second;
        commandsDue.push_back(command);
    }
}

bool GameState::onClientReady(int tick, int clientId)
{
    if (tick < currentTick)
    {
        LOG_WARN("Ignoring player ready received for client {} for past tick: {}", clientId, tick);
        return false;
    }

    // Ensure `clientsReady` has an entry for the tick in question
    auto [iter, inserted] = clientsReady.try_emplace(tick);
    auto& clientsReadyForTick = iter->second;

    // Add the given client to the ready list
    auto [_, added] = clientsReadyForTick.insert(clientId);
    if (!added)
    {
        LOG_WARN("Ignoring duplicate player ready received for client {} for tick: {}", clientId, tick);
        return false;
    }

    return true;
}

bool GameState::isWaitingForPlayers() const
{
    return bIsWaitingForPlayers;
}

std::vector<ClientInfo> GameState::getNotReadyClients() const
{
    const auto iter = clientsReady.find(currentTick);
    const std::unordered_set<int>* clientsReadyThisTick = iter != clientsReady.cend() ? &iter->second : nullptr;

    std::vector<ClientInfo> notReadyClients;

    for (const auto& client : clients)
    {
        if (!clientsReadyThisTick || !clientsReadyThisTick->contains(client.first))
        {
            notReadyClients.push_back(client.second);
        }
    }

    return notReadyClients;
}

const Camera& GameState::getCamera() const
{
    return camera;
}

const Rect& GameState::getViewport() const
{
    return viewport;
}

const PlayerContext& GameState::getPlayerContext() const
{
    return playerContext;
}

void GameState::processCommands()
{
    const auto findResult = pendingCommands.find(currentTick);
    if (findResult == pendingCommands.cend())
    {
        // No commands due
        return;
    }

    std::vector<std::shared_ptr<GameCommand>>& commandsDue = findResult->second;
    for (auto& cmd : commandsDue)
    {
        cmd->execute(*this);
    }

    pendingCommands.erase(currentTick);
    clientsReady.erase(currentTick);
}

bool GameState::isNetGame() const
{
    return app.getConnection().has_value();
}

int GameState::getNumPlayers() const
{
    return static_cast<int>(playerStates.size());
}

}  // namespace Rival
