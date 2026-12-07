#include "ui/widgets/SpriteView.h"

namespace Rival {

SpriteView::SpriteView(const SpriteVisual& sprite)
{
    setSprite(sprite);
}

void SpriteView::setSprite(const SpriteVisual& sprite)
{
    setVisual(sprite);
}

}  // namespace Rival
