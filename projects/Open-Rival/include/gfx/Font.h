#pragma once

#include <glm/glm.hpp>
#include <ft2build.h>
#include FT_FREETYPE_H

#include <memory>
#include <string>
#include <unordered_map>

#include "gfx/Renderer.h"
#include "gfx/Texture.h"

namespace Rival {

class Image;

/**
 * Data relating to a character within a Font.
 */
struct CharData
{
    std::vector<float> txCoords;  // tx1, ty1, tx2, ty2 (between 0-1)
    glm::ivec2 size;              // Width / height of this FontChar (pixels)
    glm::ivec2 bearing;           // Offset from baseline to left / top of glyph (pixels)
    int advance;                  // Offset to advance to next glyph (pixels)
};

/**
 * Wrapper around an `FT_Face` that uses RAII.
 */
class FontFace
{
public:
    FT_Face face;

    FontFace(FT_Library ft, std::string filename);
    ~FontFace();
};

/**
 * Exception thrown when a Font cannot be loaded.
 */
class FontLoadError : public std::runtime_error
{
public:
    FontLoadError(const char* message);
};

/**
 * Font that can be used to render characters.
 */
class Font
{
public:
    /**
     * Loads a font and produces a Font object backed by a texture.
     *
     * This texture contains every supported character in a single row, with
     * padding between them.
     *
     * If the font does not contain a glyph for one of our supported
     * characters, then that character will be displayed as an empty space.
     *
     * @see https://learnopengl.com/In-Practice/Text-Rendering
     */
    static std::shared_ptr<const Font> loadFont(FT_Library ft,
            std::vector<std::string> fontDirs,
            std::string fontName,
            int defaultSize,
            Renderer* renderer);

    Font(std::shared_ptr<const Texture> texture, std::unordered_map<char, CharData> chars, int defaultSize);

    /**
     * Gets the Texture that backs this Font.
     */
    std::shared_ptr<const Texture> getTexture() const
    {
        return texture;
    }

    /**
     * Gets the data pertaining to the given character.
     */
    const CharData* getCharData(char c) const;

    /**
     * Gets the data pertaining to the given character.
     */
    int getDefaultSize() const
    {
        return defaultSize;
    }

    /** Gets the factor by which glyph metrics should be multiplied to render text at the given scale. */
    float getGlyphScale(float scale) const;

    /** Gets the width of the given text when rendered at the given scale, in pixels. */
    float getTextWidth(const std::string& text, float scale) const;

    /** Gets the distance from the top of a line of text to its baseline at the given scale, in pixels. */
    float getAscent(float scale) const;

    /** Gets the height of a line of text at the given scale, in pixels. */
    float getLineHeight(float scale) const;

private:
    static std::shared_ptr<const Font> loadFont(
            FT_Library ft, std::string filename, int defaultSize, Renderer* renderer);

    static unsigned char getCharCode(unsigned char c, FT_Byte charOffset);
    static inline int makePrintable(unsigned char c);
    static CharData makeChar(FT_GlyphSlot& glyph, int x, int imgWidth, int imgHeight);
    static void copyCharImage(FT_GlyphSlot& glyph, Image& target, int x);
    static std::vector<std::uint8_t> bitmapToVector(FT_Bitmap& bmp);
    static std::vector<std::uint8_t> monoBitmapToVector(FT_Bitmap& bmp);
    static std::vector<std::uint8_t> grayBitmapToVector(FT_Bitmap& bmp);
    static TextureProperties createTextureProperties(const FT_Face& face);

public:
    /**
     * Characters that can be rendered using this font.
     */
    static const std::string supportedChars;

    /**
     * Empty space around each character in the font texture, in texels.
     *
     * Effects that sample beyond a character's bounds (e.g. glow) must not reach further than this, otherwise they
     * would pick up neighbouring characters.
     */
    static constexpr int charPadding = 8;

    /**
     * Font height to use when generating the texture.
     *
     * It is best to use the highest value we will need here so that the
     * font can be rendered at any size later without the quality suffering.
     */
    static constexpr int fontHeight = 32;

private:
    /**
     * Texture containing rendered bitmap characters.
     */
    std::shared_ptr<const Texture> texture;

    /**
     * Data for each character in the font.
     */
    std::unordered_map<char, CharData> chars;

    /**
     * The size at which the font is rendered when scale = 1.
     */
    int defaultSize;

    /** Highest any character rises above the baseline, in font texture pixels. */
    int ascent = 0;

    /** Lowest any character falls below the baseline, in font texture pixels. */
    int descent = 0;
};

}  // namespace Rival
