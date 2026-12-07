#pragma once

#include "ui/UIElement.h"

namespace Rival {

/** Element that displays a sprite. By default, it is the size of a single sprite. */
class SpriteView : public UIElement
{
public:
    explicit SpriteView(const SpriteVisual& sprite);

    void setSprite(const SpriteVisual& sprite);
};

}  // namespace Rival
