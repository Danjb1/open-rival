#include "ui/widgets/Label.h"

#include <variant>

namespace Rival {

Label::Label(const TextSpan& span, const TextProperties& properties)
{
    setText(span, properties);
}

void Label::setText(const TextSpan& span, const TextProperties& properties)
{
    setVisual(TextVisual { span, properties });
}

void Label::setGlow(bool hasGlow)
{
    TextVisual text = std::get<TextVisual>(*getVisual());
    text.properties.hasGlow = hasGlow;
    setVisual(text);
}

}  // namespace Rival
