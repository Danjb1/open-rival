#pragma once

#include "ui/UIElement.h"

namespace Rival {

/** Element that displays a solid-coloured box. Boxes have no natural size, so this should be given a size. */
class BoxView : public UIElement
{
public:
    explicit BoxView(const BoxVisual& box);
};

}  // namespace Rival
