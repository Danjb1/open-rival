#pragma once

#include <glm/vec2.hpp>
#include <glm/vec4.hpp>

#include <memory>
#include <string>
#include <variant>

#include "gfx/Text.h"

namespace Rival {

class Spritesheet;
class TextureAtlas;

/** A solid-coloured box that fills the element. */
struct BoxVisual
{
    /** RGBA, in the range 0-1. */
    glm::vec4 color { 1.f, 1.f, 1.f, 1.f };

    /** Boxes have no natural size. */
    glm::ivec2 getNaturalSize() const;

    bool operator==(const BoxVisual& other) const = default;
};

/** An image from a texture atlas, stretched to fill the element. */
struct ImageVisual
{
    /** Once an element is showing an image, it should not switch to an image from a different atlas. */
    std::shared_ptr<const TextureAtlas> atlas;
    std::string imageKey;

    /** Gets the size of the image. */
    glm::ivec2 getNaturalSize() const;

    bool operator==(const ImageVisual& other) const = default;
};

/** A sprite from a spritesheet, stretched to fill the element. */
struct SpriteVisual
{
    /** Once an element is showing a sprite, it should not switch to a sprite from a different spritesheet. */
    std::shared_ptr<const Spritesheet> spritesheet;
    int spriteIndex = 0;

    /** If false, the palette's transparent color is drawn as-is (e.g. for portraits, which use it as a background). */
    bool isTransparent = true;

    /** Gets the size of a single sprite. */
    glm::ivec2 getNaturalSize() const;

    bool operator==(const SpriteVisual& other) const = default;
};

/** A single line of text, drawn from the element's top-left corner. */
struct TextVisual
{
    TextSpan span;
    TextProperties properties;

    /** Gets the width of the text, and the height of a line. */
    glm::ivec2 getNaturalSize() const;

    bool operator==(const TextVisual& other) const = default;
};

/** Describes how a UIElement should be drawn, independent of any graphics API. */
using UIVisual = std::variant<BoxVisual, ImageVisual, SpriteVisual, TextVisual>;

/** Gets the size at which a visual would naturally be drawn. */
glm::ivec2 getNaturalSize(const UIVisual& visual);

}  // namespace Rival
