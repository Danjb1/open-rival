#include "ui/widgets/Button.h"

#include "ui/widgets/Label.h"

namespace Rival {

Button::Button(const UIVisual& newNormalVisual, const UIVisual& newPressedVisual)
    : normalVisual(newNormalVisual)
    , pressedVisual(newPressedVisual)
{
    setVisual(normalVisual);
}

void Button::setOnClick(std::function<void()> callback)
{
    onClick = std::move(callback);
}

void Button::setText(const TextSpan& span, const TextProperties& properties)
{
    TextProperties labelProperties = properties;
    labelProperties.hasGlow = isPressed;

    if (label)
    {
        label->setText(span, labelProperties);
        return;
    }

    auto newLabel = std::make_unique<Label>(span, labelProperties);
    newLabel->setAnchor(Anchor::Centre);
    label = newLabel.get();
    addChild(std::move(newLabel));
}

void Button::onMouseExit()
{
    // Moving off the button cancels the press
    setPressed(false);
}

bool Button::onMouseMoveEvent(const MouseMoveEvent&)
{
    return true;
}

bool Button::onMouseButtonEvent(const MouseButtonEvent& evt)
{
    if (evt.button != MouseButton::Left)
    {
        return false;
    }

    if (evt.isPress)
    {
        setPressed(true);
        return true;
    }

    setPressed(false);

    // TODO: Only click if the press also started on this button
    if (onClick)
    {
        onClick();
    }

    return true;
}

void Button::setPressed(bool newIsPressed)
{
    isPressed = newIsPressed;
    setVisual(isPressed ? pressedVisual : normalVisual);

    if (label)
    {
        label->setGlow(isPressed);
    }
}

}  // namespace Rival
