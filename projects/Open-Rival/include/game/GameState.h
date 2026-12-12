#pragma once

#include <memory>
#include <random>
#include <unordered_map>
#include <unordered_set>

#include "application/State.h"
#include "commands/GameCommand.h"
#include "game/GameInterface.h"
#include "game/MousePicker.h"
#include "game/PlayerContext.h"
#include "game/PlayerState.h"
#include "game/World.h"
#include "gfx/Camera.h"
#include "gfx/Renderer.h"
#include "net/ClientInfo.h"
#include "net/packet-handlers/PacketHandler.h"
#include "net/packets/Packet.h"
#include "utils/Rect.h"

namespace Rival {

class Application;
class EntityFactory;
class PacketHandler;

/**
 * Represents an optional direction along a given axis.
 */
enum class Direction : std::int8_t
{
    Decreasing = -1,
    None = 0,
    Increasing = 1
};

/**
 * Holds the current player input.
 */
struct PlayerInput
{
    Direction lastDirectionX = Direction::None;
    Direction lastDirectionY = Direction::None;
};

/**
 * Application state active when in-game.
 */
class GameState
    : public State
    , public PlayerStore
    , public GameCommandInvoker
    , public GameCommandContext
{

public:
    GameState(Application& app,
            std::unique_ptr<World> world,
            std::unordered_map<int, PlayerState> playerStates,
            std::unordered_map<int, ClientInfo> clients,
            int localPlayerId,
            std::shared_ptr<std::mt19937> randomizer,
            std::shared_ptr<const EntityFactory> entityFactory);

    // Begin State override
    void onLoad() override;
    void onKeyEvent(const KeyEvent& evt) override;
    void onMouseButtonEvent(const MouseButtonEvent& evt) override;
    void onMouseWheelEvent(const MouseWheelEvent& evt) override;
    void onWindowResized() override;
    void update(int delta) override;
    void render(const FrameTiming& frameTiming) override;
#ifdef ENABLE_IMGUI
    void buildImGui() override;
#endif
    // End State override

    // Begin WorldStore override
    World& getWorld() override;
    // End WorldStore override

    // Begin GameCommandContext override
    const EntityFactory& getEntityFactory() const override;
    // End GameCommandContext override

    // Begin PlayerStore override
    int getNumPlayers() const override;
    int getLocalPlayerId() const override;
    const PlayerState& getLocalPlayerState() const override;
    const PlayerState* getPlayerState(int playerId) const override;
    bool isLocalPlayer(int playerId) const override;
    bool isSameTeam(int playerId) const override;
    // End PlayerStore override

    // Begin GameCommandInvoker override
    void dispatchCommand(std::shared_ptr<GameCommand> command) override;
    // End GameCommandInvoker override

    void scheduleCommand(std::shared_ptr<GameCommand> command, int tick);
    /** Registers that a client has sent its commands for the given tick.
     * Returns false if the packet should be ignored (e.g. it is a duplicate). */
    bool onClientReady(int tick, int clientId);
    bool isWaitingForPlayers() const;
    std::vector<ClientInfo> getNotReadyClients() const;

    const Camera& getCamera() const;
    const Rect& getViewport() const;
    const PlayerContext& getPlayerContext() const;

    bool isBlackLayerEnabled() const
    {
        return blackLayerEnabled;
    }

    bool isFogLayerEnabled() const
    {
        return fogLayerEnabled;
    }

private:
    void updateGame(int delta);
    Rect calculateViewport() const;
    glm::ivec2 getUISize() const;
    bool isTickReady() const;
    void pollNetwork();
    void earlyUpdateEntities() const;
    void updateEntities(int delta) const;
    void respondToInput();
    void sendOutgoingCommands();
    void processCommands();
    bool isNetGame() const;
    void requestAttackMode();

private:
    /** Player ID of the local player.
     * In a single-player game or when hosting, this is always zero. When joining a net game, this is allocated by the
     * server. */
    int localPlayerId = 0;

    /** Map of client ID -> ClientInfo. */
    std::unordered_map<int, ClientInfo> clients;

    /** Map of player ID -> player state. */
    std::unordered_map<int, PlayerState> playerStates;

    /** The current World. */
    std::unique_ptr<World> world;

    /** Random engine used to generate random numbers. */
    std::shared_ptr<std::mt19937> randomizer;

    /** Factory used to create new Entities. */
    std::shared_ptr<const EntityFactory> entityFactory;

    /** Scale at which the in-game UI is rendered (1 = pixel-perfect). */
    float uiScale;

    /** The rectangle on the screen to which the game is rendered (pixels). */
    Rect viewport;

    /** The camera that defines the area of the game world to render. */
    Camera camera;

    /** Local player context. */
    PlayerContext playerContext;

    /** The in-game UI. */
    GameInterface gameInterface;

    /** Object used to find what's under the mouse. */
    std::shared_ptr<MousePicker> mousePicker;

    /** Registered PacketHandlers by packet type. */
    std::unordered_map<PacketType, std::unique_ptr<PacketHandler>> packetHandlers;

    /** Commands ready to be executed, indexed by the tick number when they are due. */
    std::unordered_map<int, std::vector<std::shared_ptr<GameCommand>>> pendingCommands;

    /** Clients for whom we have received commands, indexed by tick number. */
    std::unordered_map<int, std::unordered_set<int>> clientsReady;

    /** Commands queued for sending over the network. */
    std::vector<std::shared_ptr<GameCommand>> outgoingCommands;

    /** The current player input. */
    PlayerInput playerInput = {};

    /** Tick number, incremented with each update. */
    int currentTick = 0;

    /** Flag set to true when waiting for network player input. */
    bool bIsWaitingForPlayers = false;

    /** Whether unexplored tiles are hidden. */
    bool blackLayerEnabled = true;

    /** Whether tiles outside the local player's current sight are fogged. */
    bool fogLayerEnabled = true;
};

}  // namespace Rival
