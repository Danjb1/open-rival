#pragma once

#include <ft2build.h>
#include FT_FREETYPE_H

#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <utility>  // std::move

#include "application/Resources.h"
#include "audio/AudioSystem.h"
#include "net/Connection.h"
#include "net/Server.h"
#include "utils/JsonFwd.h"
#include "window/Window.h"

namespace Rival {

class Socket;
class State;
class Renderer;

/**
 * Manages the application as a whole.
 * Holds references to all of our subsystems, runs the game loop and switches between "states" (e.g. menu, game).
 */
class Application : public WindowListener
{
public:
    Application(json& cfg,
            Window* window,
            Input& input,
            Renderer* renderer,
            AudioSystem& audioSystem,
            Resources& res,
            FT_Library fontLib,
            float uiScale);

    /**
     * Runs the Application until the user exits.
     */
    void start(std::unique_ptr<State> state);

    // Begin WindowListener override
    void onExitRequested() override;
    void onFocusLost() override;
    void onWindowResized() override;
    void onWindowExposed() override;
    void onKeyEvent(const KeyEvent& evt) override;
    void onMouseButtonEvent(const MouseButtonEvent& evt) override;
    void onMouseMoveEvent(const MouseMoveEvent& evt) override;
    void onMouseWheelEvent(const MouseWheelEvent& evt) override;
    // End WindowListener override

    void requestExit()
    {
        exiting = true;
    }

    void setState(std::unique_ptr<State> newState)
    {
        nextState = std::move(newState);
    }

    State& getState()
    {
        return *state;
    }

    std::optional<Connection>& getConnection()
    {
        return connection;
    }

    /** Starts a server and connects to it. */
    void startServer(std::uint16_t port);

    /** Connects to a server. */
    void connectToServer(const std::string& address, std::uint16_t port);

    Window* getWindow() const
    {
        return window;
    }

    const Input& getInput() const
    {
        return input;
    }

    Renderer* getRenderer() const
    {
        return renderer;
    }

    json& getConfig()
    {
        return cfg;
    }

    const json& getConfig() const
    {
        return cfg;
    }

    AudioSystem& getAudioSystem()
    {
        return audioSystem;
    }

    Resources& getResources()
    {
        return res;
    }

    FT_Library getFontLibrary() const
    {
        return fontLib;
    }

    /** Gets the scale at which the in-game UI and cursor are rendered (1 = pixel-perfect). */
    float getUIScale() const
    {
        return uiScale;
    }

private:
    void makeNextStateActive();

    /** Renders the current State and presents it to the window. */
    void renderFrame(const FrameTiming& frameTiming);

#ifdef ENABLE_IMGUI
    /** Builds the ImGui UI for the current frame. */
    void buildImGui();
#endif

private:
    bool exiting { false };

#ifdef ENABLE_IMGUI
    /** Whether to show the ImGui window (toggled with the backtick key). */
    bool isImGuiVisible { false };
#endif

    // Subsystems and resources
    json& cfg;
    Window* window;
    Input& input;
    Renderer* renderer;
    AudioSystem& audioSystem;
    Resources& res;
    FT_Library fontLib;
    float uiScale;

    std::unique_ptr<State> state;
    std::unique_ptr<State> nextState;

    std::optional<Server> server;
    std::optional<Connection> connection;
    std::shared_ptr<PacketFactory> packetFactory;

    float gameSpeed = 1.f;
};

}  // namespace Rival
