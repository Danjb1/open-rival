#include "game/GameInterface.h"

#include <algorithm>  // std::max
#include <cmath>      // std::ceil

#include "application/Resources.h"
#include "entity/Unit.h"
#include "entity/components/PortraitComponent.h"
#include "game/InventoryComponent.h"
#include "game/PlayerContext.h"
#include "game/PlayerState.h"
#include "game/Race.h"
#include "gfx/Font.h"
#include "gfx/opengl/renderable/TextRenderable.h"
#include "ui/containers/FlatContainer.h"
#include "ui/widgets/BoxView.h"
#include "ui/widgets/ImageView.h"
#include "ui/widgets/Label.h"
#include "ui/widgets/SpriteView.h"

namespace Rival {

GameInterface::GameInterface(const Resources& res, const PlayerStore& playerStore, const PlayerContext& playerContext)
    : res(res)
    , playerContext(playerContext)
    , isGreenskin(playerStore.getLocalPlayerState().getRace() == Race::Greenskin)
{
    auto bar = std::make_unique<FlatContainer>(FlatDirection::Horizontal);
    bar->setAnchor(Anchor::Bottom);
    bar->setResizeMode(ResizeMode::Stretch, ResizeMode::Fixed);

    bar->addChild(createMinimapPanel());
    bar->addChild(createMainPanel());

    // On wider screens, fill the gap between the main panel and the stats panel.
    // TODO: Find some suitable artwork for this.
    auto filler = std::make_unique<BoxView>(BoxVisual { { 0.f, 0.f, 0.f, 1.f } });
    filler->setResizeMode(ResizeMode::Stretch, ResizeMode::Stretch);
    bar->addChild(std::move(filler));

    bar->addChild(std::make_unique<ImageView>(
            ImageVisual { res.getUiTextureAtlas(), isGreenskin ? "img_ui_1136.tga" : "img_ui_1070.tga" }));

    uiRoot.addChild(std::move(bar));
    uiRoot.addChild(createWaitingMessage());
}

std::unique_ptr<UIElement> GameInterface::createMinimapPanel() const
{
    auto panel = std::make_unique<UIElement>();

    auto leftBorder = std::make_unique<ImageView>(ImageVisual { res.getUiTextureAtlas(), "img_ui_1060.tga" });
    panel->addChild(std::move(leftBorder));

    auto topBorder = std::make_unique<ImageView>(ImageVisual { res.getUiTextureAtlas(), "img_ui_1058.tga" });
    topBorder->setOffset({ 5, 0 });
    panel->addChild(std::move(topBorder));

    auto bottomBorder = std::make_unique<ImageView>(ImageVisual { res.getUiTextureAtlas(), "img_ui_1059.tga" });
    bottomBorder->setAnchor(Anchor::BottomLeft);
    bottomBorder->setOffset({ 5, 0 });
    panel->addChild(std::move(bottomBorder));

    return panel;
}

std::unique_ptr<UIElement> GameInterface::createMainPanel()
{
    auto container = std::make_unique<FlatContainer>(FlatDirection::Vertical);

    auto panelOwner = std::make_unique<ImageView>(getPanelImage(false));
    mainPanel = panelOwner.get();

    auto resourcesOverlay =
            std::make_unique<ImageView>(ImageVisual { res.getUiTextureAtlas(), "resources_overlay.tga" });
    resourcesOverlay->setAnchor(Anchor::BottomRight);
    resourcesOverlay->setOffset({ -1, 0 });
    mainPanel->addChild(std::move(resourcesOverlay));

    // Portraits use color 0 for their background, so must be drawn without transparency
    const glm::ivec2 portraitPos { 240, 3 };
    auto portraitOwner = std::make_unique<SpriteView>(SpriteVisual { res.getPortraitSpritesheet(), 0, false });
    portraitOwner->setOffset(portraitPos);
    portrait = portraitOwner.get();
    mainPanel->addChild(std::move(portraitOwner));

    // The name's baseline sits a fixed distance below the top of the portrait
    const TextProperties nameProperties { res.getFontSmall() };
    const int nameBaselineY = portraitPos.y + 12;
    const int nameAscent = static_cast<int>(nameProperties.font->getAscent(nameProperties.scale));
    auto nameOwner = std::make_unique<Label>(TextSpan { "", TextRenderable::defaultColor }, nameProperties);
    nameOwner->setOffset({ portraitPos.x + portraitWidth, nameBaselineY - nameAscent });
    nameLabel = nameOwner.get();
    mainPanel->addChild(std::move(nameOwner));

    auto statusBar = std::make_unique<ImageView>(
            ImageVisual { res.getUiTextureAtlas(), isGreenskin ? "status_bar_greenskin.tga" : "status_bar.tga" });

    container->addChild(std::move(panelOwner));
    container->addChild(std::move(statusBar));
    return container;
}

ImageVisual GameInterface::getPanelImage(bool showInventory) const
{
    if (isGreenskin)
    {
        return { res.getUiTextureAtlas(),
            showInventory ? "ui_panel_greenskin_inventory.tga" : "ui_panel_greenskin.tga" };
    }
    return { res.getUiTextureAtlas(), showInventory ? "ui_panel_inventory.tga" : "ui_panel.tga" };
}

std::unique_ptr<UIElement> GameInterface::createWaitingMessage()
{
    // TMP: Hardcoded layout until we have a proper design for this
    const TextProperties textProperties { res.getFontRegular() };
    const int rowHeight = 32;
    const int indent = 32;
    const int baselineY = 100;
    const int ascent = static_cast<int>(textProperties.font->getAscent(textProperties.scale));
    const int lineHeight = static_cast<int>(std::ceil(textProperties.font->getLineHeight(textProperties.scale)));

    auto message = std::make_unique<UIElement>();
    message->setOffset({ 100, baselineY - ascent });
    message->setVisible(false);
    waitingMessage = message.get();

    message->addChild(
            std::make_unique<Label>(TextSpan { "Waiting for players:", TextRenderable::defaultColor }, textProperties));

    auto playerList = std::make_unique<FlatContainer>(FlatDirection::Vertical, std::max(0, rowHeight - lineHeight));
    playerList->setOffset({ indent, rowHeight });
    waitingPlayerList = playerList.get();
    message->addChild(std::move(playerList));

    return message;
}

void GameInterface::refreshWaitingMessage(const std::vector<std::string>& newWaitingForPlayerNames)
{
    waitingMessage->setVisible(!newWaitingForPlayerNames.empty());

    if (newWaitingForPlayerNames == waitingForPlayerNames)
    {
        return;
    }
    waitingForPlayerNames = newWaitingForPlayerNames;

    while (!waitingPlayerList->getAllChildren().empty())
    {
        waitingPlayerList->removeChild(waitingPlayerList->getAllChildren().front().get());
    }

    const TextProperties textProperties { res.getFontRegular() };
    for (const std::string& name : waitingForPlayerNames)
    {
        waitingPlayerList->addChild(
                std::make_unique<Label>(TextSpan { name, TextRenderable::defaultColor }, textProperties));
    }
}

void GameInterface::update(const glm::ivec2& uiSize, const std::vector<std::string>& newWaitingForPlayerNames)
{
    refreshWaitingMessage(newWaitingForPlayerNames);

    ImageVisual panelImage = getPanelImage(isInventoryVisible());
    mainPanel->setImage(panelImage);

    int portraitId = -1;
    const bool portraitVisible = isPortraitVisible(portraitId);
    portrait->setVisible(portraitVisible);
    if (portraitVisible)
    {
        portrait->setSprite({ res.getPortraitSpritesheet(), portraitId, false });
    }

    std::string name;
    const bool nameVisible = isNameVisible(name);
    nameLabel->setVisible(nameVisible);
    if (nameVisible)
    {
        nameLabel->setText({ name, TextRenderable::defaultColor }, { res.getFontSmall() });
    }

    layout(uiSize);
}

void GameInterface::layout(const glm::ivec2& uiSize)
{
    uiRoot.update(uiSize);
}

const UIRoot& GameInterface::getUIRoot() const
{
    return uiRoot;
}

bool GameInterface::isInventoryVisible() const
{
    if (playerContext.weakSelectedEntities.size() != 1)
    {
        // We can only show the inventory if 1 exactly unit is selected
        return false;
    }

    auto selectedEntity = playerContext.weakSelectedEntities[0].lock();
    if (!selectedEntity)
    {
        return false;
    }

    auto inventory = selectedEntity->getComponent<InventoryComponent>(InventoryComponent::key);

    return inventory != nullptr;
}

bool GameInterface::isPortraitVisible(int& outPortraitId) const
{
    if (playerContext.weakSelectedEntities.empty())
    {
        // No selection
        return false;
    }

    if (playerContext.weakSelectedEntities.size() > 1)
    {
        outPortraitId = multiSelectionPortraitId;
        return true;
    }

    auto selectedEntity = playerContext.weakSelectedEntities[0].lock();
    if (!selectedEntity)
    {
        return false;
    }

    auto portraitComp = selectedEntity->getComponent<PortraitComponent>(PortraitComponent::key);
    if (!portraitComp)
    {
        return false;
    }

    outPortraitId = portraitComp->getPortraitId();
    return true;
}

bool GameInterface::isNameVisible(std::string& outName) const
{
    if (playerContext.weakSelectedEntities.empty())
    {
        // No selection
        return false;
    }

    if (playerContext.weakSelectedEntities.size() > 1)
    {
        // TMP
        outName = "Selection";
        return true;
    }

    auto selectedEntity = playerContext.weakSelectedEntities[0].lock();
    if (!selectedEntity)
    {
        return false;
    }

    Unit* unit = selectedEntity->as<Unit>();
    if (!unit)
    {
        return false;
    }

    outName = unit->getName();
    return true;
}

}  // namespace Rival
