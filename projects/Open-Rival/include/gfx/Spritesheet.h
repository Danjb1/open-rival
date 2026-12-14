#pragma once

#include <memory>
#include <vector>

namespace Rival {

class Texture;

/**
 * Wrapper around a texture that defines how it divides into individual images.
 */
class Spritesheet
{
public:
    Spritesheet(std::shared_ptr<const Texture> texture,
            int width,
            int height,
            int padding,
            std::shared_ptr<const Texture> teamColorMask = nullptr);

    const std::vector<float> getTexCoords(int index) const;

    /** Gets the width of one image within the texture. */
    int getWidth() const
    {
        return width;
    }

    /** Gets the height of one image within the texture. */
    int getHeight() const
    {
        return height;
    }

public:
    std::shared_ptr<const Texture> texture;

    /** Optional texture with the same layout as `texture`, holding the team color offset (0-5) of each pixel, or 255
     * for pixels that are not team colors. */
    std::shared_ptr<const Texture> teamColorMask;

private:
    // Width of one image within the texture
    const int width;

    // Height of one image within the texture
    const int height;

    // Padding around each image within the texture
    const int padding;

    // Width of one image - plus its padding - within the texture
    const int paddedWidth;

    // Height of one image - plus its padding - within the texture
    const int paddedHeight;

    // Number of columns in the texture
    const int xSize;

    // Number of rows in the texture
    const int ySize;
};

}  // namespace Rival
