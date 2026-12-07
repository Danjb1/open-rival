#include "utils/SDLWrapper.h"  // Needed for SDL_Quit
#ifdef ENABLE_IMGUI
#include <imgui.h>
#endif
#include <spdlog/spdlog.h>

#include <algorithm>  // std::max
#include <memory>
#include <stdexcept>
#include <string>
#include <tuple>  // std::forward_as_tuple
#include <unordered_map>
#include <utility>  // std::move, std::piecewise_construct

#include "Version.h"

#include "application/Application.h"
#include "audio/openal/OpenALAudioSystem.h"
#include "gfx/opengl/GLRenderer.h"
#include "input/Input.h"
#include "main/ProgramOptions.h"
#include "menus/lobby/LobbyState.h"
#include "menus/mainmenu/MainMenuState.h"
#include "net/NetUtils.h"
#include "utils/ConfigUtils.h"
#include "utils/JsonUtils.h"
#include "utils/LogUtils.h"
#include "window/sdl/SDLWindowImpl.h"

using namespace Rival;

// TODO: this should be wrapped in a class that uses RAII
static FT_Library fontLib = nullptr;

#ifdef ENABLE_IMGUI
/** Owns the ImGui context for as long as it is in scope.
 * This must outlive the Window and Renderer, since they initialize / shut down the ImGui backends. */
class ImGuiContextScope
{
public:
    ImGuiContextScope()
    {
        IMGUI_CHECKVERSION();
        ImGui::CreateContext();
    }

    ~ImGuiContextScope()
    {
        ImGui::DestroyContext();
    }

    // Disable moving / copying
    ImGuiContextScope(const ImGuiContextScope&) = delete;
    ImGuiContextScope(ImGuiContextScope&&) = delete;
    ImGuiContextScope& operator=(const ImGuiContextScope&) = delete;
    ImGuiContextScope& operator=(ImGuiContextScope&&) = delete;
};
#endif

static void initLogging(const json& cfg)
{
    const std::string defaultLogLevel = "info";
    const std::string logLevel = ConfigUtils::get(cfg, "logLevel", defaultLogLevel);
    const bool logToConsole = ConfigUtils::get(cfg, "logToConsole", false);
    const bool logToFile = ConfigUtils::get(cfg, "logToFile", true);
    LogUtils::initLogging(logLevel, logToConsole, logToFile, "Open-Rival");
    LogUtils::makeLogCategories(cfg, defaultLogLevel);
}

static float readUIScale(const json& cfg)
{
    const float uiScale = ConfigUtils::get(cfg, "uiScale", 1.0f);
    if (uiScale <= 0.f)
    {
        LOG_WARN("Invalid uiScale: {}", uiScale);
        return 1.0f;
    }
    return uiScale;
}

static void startApplication(const ProgramOptions& options)
{
    // Read the config file first, since this determines our logging capabilities
    json cfg = JsonUtils::readJsonFile("config.json");

    // Initialize logging nice and early
    initLogging(cfg);

    // Initialize engine subsystems
#ifdef ENABLE_IMGUI
    // --- ImGui ---
    ImGuiContextScope imGuiContext;
#endif

    // --- Window ---
    // Note that the Window keeps a pointer to the title, so we use a string literal here
    const int windowWidth = (std::max)(Window::minWidth, ConfigUtils::get(cfg, "windowWidth", Window::minWidth));
    const int windowHeight = (std::max)(Window::minHeight, ConfigUtils::get(cfg, "windowHeight", Window::minHeight));
    SDLWindowImpl window(windowWidth, windowHeight, "Rival Realms (Open-Rival v" OPEN_RIVAL_VERSION_STRING ")");
    if (options.hasWindowPosition())
    {
        auto windowPos = options.getWindowPos();
        window.setPos(windowPos.x, windowPos.y);
    }

    // --- Input ---
    Input input;

    // --- Rendering ---
    const float uiScale = readUIScale(cfg);
    GLRenderer renderer(&window, input, uiScale);

    // --- Fonts ---
    if (FT_Error err = FT_Init_FreeType(&fontLib))
    {
        throw std::runtime_error("Failed to initialize FreeType library: " + std::to_string(err));
    }

    // Load resources
    Resources res;
    ResourceLoader(cfg, &renderer, fontLib, res);

    // --- Audio ---
    OpenALAudioSystem audioSystem;
    audioSystem.setMidiActive(ConfigUtils::get(cfg, "midiEnabled", true));
    audioSystem.setSoundActive(ConfigUtils::get(cfg, "soundEnabled", true));
    audioSystem.prepareSounds(res.getAllSounds());

    // TODO: this should be wrapped in a class that uses RAII
    NetUtils::initNetworking();

    // Create the application
    Application app(cfg, &window, input, &renderer, audioSystem, res, fontLib, uiScale);

    // In multiplayer, go directly to the lobby
    if (options.isNetworked())
    {
        // Host or join a game;
        // eventually this will be handled before we enter the LobbyState
        if (options.isHost())
        {
            app.startServer(options.getPort());
        }
        else if (options.isClient())
        {
            app.connectToServer(options.getHostAddress(), options.getPort());
        }

        std::string playerName = options.isHost() ? "Host" : "Client";
        std::unique_ptr<State> initialState = std::make_unique<LobbyState>(app, playerName, options.isHost());
        app.start(std::move(initialState));
    }
    else
    {
        // Start in the main menu
        std::unique_ptr<State> initialState = std::make_unique<MainMenuState>(app);
        app.start(std::move(initialState));
    }
}

static int tryStartApplication(const ProgramOptions& options)
{
#if DEBUG
    // In debug builds we don't catch exceptions because we want them to be caught by the debugger
    startApplication(options);

#else
    // Fail gracefully in release builds
    try
    {
        startApplication(options);
    }
    catch (const std::exception& e)
    {
        LOG_ERROR("Unhandled error during initialization or gameplay: {}", e.what());
        return 1;
    }
#endif

    return 0;
}

static void shutdown()
{
    LOG_DEBUG("Performing clean-up...");
    NetUtils::destroyNetworking();
    FT_Done_FreeType(fontLib);

    // TODO: SDL initialization / destruction should be wrapped in a class that uses RAII
    SDL_Quit();
}

/*
 * Call our normal main function from WinMain.
 * WinMain is used when building with the WIN32_EXECUTABLE flag.
 */
#ifdef _WIN32
#include <windows.h>

extern int main(int argc, char* argv[]);

int WinMain(_In_ HINSTANCE, _In_opt_ HINSTANCE, _In_ LPSTR, _In_ int)
{
    return main(__argc, __argv);
}
#endif

/**
 * Entry point for the application.
 */
int main(int argc, char* argv[])
{
    // Parse command-line parameters
    ProgramOptions options(argc, argv);
    if (options.hasError())
    {
        LOG_ERROR("{}", options.getError());
        return -1;
    }

    int exitCode = tryStartApplication(options);
    shutdown();

    return exitCode;
}
