#pragma once

#include <glm/vec2.hpp>

#include <memory>
#include <string>
#include <vector>

#include "ui/UIRoot.h"

namespace Rival {

class ImageView;
class Label;
class PlayerStore;
class Resources;
class SpriteView;
class UIElement;
struct PlayerContext;

/**
 * The in-game UI.
 *
 * This spans the bottom of the screen. At the original resolution (800x600) it matches the original game; on wider
 * screens, it stretches horizontally to fill the space.
 */
class GameInterface
{
public:
    /** Height of the in-game UI, in UI co-ordinates. */
    static constexpr int uiHeight = 144;

    /** Size of a unit portrait, in UI co-ordinates. */
    static constexpr int portraitWidth = 42;
    static constexpr int portraitHeight = 45;

    GameInterface(const Resources& res, const PlayerStore& playerStore, const PlayerContext& playerContext);

    // Elements hold pointers into the UI tree
    GameInterface(const GameInterface&) = delete;
    GameInterface& operator=(const GameInterface&) = delete;

    /** Refreshes the UI to reflect the current game state, then lays it out to fill the given UI size.
     * If `waitingForPlayerNames` is not empty, a message is shown listing those players. */
    void update(const glm::ivec2& uiSize, const std::vector<std::string>& waitingForPlayerNames);

    /** Lays out the UI to fill the given UI size, without otherwise changing it. */
    void layout(const glm::ivec2& uiSize);

    const UIRoot& getUIRoot() const;

private:
    std::unique_ptr<UIElement> createMinimapPanel() const;
    std::unique_ptr<UIElement> createMainPanel();
    ImageVisual getPanelImage(bool showInventory) const;
    std::unique_ptr<UIElement> createWaitingMessage();
    void refreshWaitingMessage(const std::vector<std::string>& waitingForPlayerNames);

    bool isInventoryVisible() const;
    bool isPortraitVisible(int& outPortraitId) const;
    bool isNameVisible(std::string& outName) const;

private:
    // TMP: Portrait to show when multiple units are selected
    static constexpr int multiSelectionPortraitId = 108;

    const Resources& res;
    const PlayerContext& playerContext;
    const bool isGreenskin;

    UIRoot uiRoot;

    // Elements that change during the game (owned by uiRoot)
    ImageView* mainPanel = nullptr;
    SpriteView* portrait = nullptr;
    Label* nameLabel = nullptr;
    UIElement* waitingMessage = nullptr;
    UIElement* waitingPlayerList = nullptr;

    /** Players currently listed in the waiting message. */
    std::vector<std::string> waitingForPlayerNames;
};

}  // namespace Rival
