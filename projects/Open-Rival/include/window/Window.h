#pragma once

#include <string>
#include <vector>

#include "input/Input.h"

namespace Rival {

class WindowListener
{
public:
    virtual ~WindowListener() = default;

    virtual void onExitRequested() = 0;
    virtual void onFocusLost() = 0;
    virtual void onWindowResized() = 0;

    /** Called when the window contents need to be redrawn immediately (e.g. while the window is being resized, during
     * which time the game loop is blocked). */
    virtual void onWindowExposed() = 0;
    virtual void onKeyEvent(const KeyEvent& evt) = 0;
    virtual void onMouseButtonEvent(const MouseButtonEvent& evt) = 0;
    virtual void onMouseMoveEvent(const MouseMoveEvent& evt) = 0;
    virtual void onMouseWheelEvent(const MouseWheelEvent& evt) = 0;
};

class Window
{
public:
    /** Minimum window size, in pixels; the UI is designed for the original resolution. */
    static constexpr int minWidth = 800;
    static constexpr int minHeight = 600;

    Window(int width, int height, const char* title);
    virtual ~Window() = default;

    // Disable moving / copying
    Window(const Window& other) = delete;
    Window(Window&& other) = delete;
    Window& operator=(const Window& other) = delete;
    Window& operator=(Window&& other) = delete;

    virtual void swapBuffers() const = 0;
    virtual void setPos(int x, int y) = 0;
    virtual void pollEvents() = 0;

#ifdef ENABLE_IMGUI
    /** Prepares the ImGui platform backend for a new frame. */
    virtual void beginImGuiFrame() = 0;
#endif

    void setListener(WindowListener* listener);

    int getWidth() const
    {
        return width;
    }

    int getHeight() const
    {
        return height;
    }

    double getAspectRatio() const
    {
        return aspectRatio;
    }

    bool isVsyncEnabled() const
    {
        return vsyncEnabled;
    }

protected:
    /** Records a new window size (in pixels). */
    void setSize(int newWidth, int newHeight);

protected:
    WindowListener* listener = nullptr;
    int width;
    int height;
    double aspectRatio;
    const char* title;
    bool vsyncEnabled { false };
};

}  // namespace Rival
