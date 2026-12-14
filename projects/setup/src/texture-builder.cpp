#include "texture-builder.h"

#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <map>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

#include "utils/MathUtils.h"

#include "setup-utils.h"

namespace fs = std::filesystem;

namespace Rival { namespace Setup {

// A border between images prevents texture bleeding
const int atlasPadding = 1;  // px

const int maxTextureSize = 2048;

///////////////////////////////////////////////////////////////////////////
// Comparison functions
///////////////////////////////////////////////////////////////////////////

/**
 * Compare function to sort Images by size - largest first.
 */
bool compareImagesLargestFirst(const NamedImage& img1, const NamedImage& img2)
{
    // returns true if img1 comes before img2
    int img1Area = img1.image.getWidth() * img1.image.getHeight();
    int img2Area = img2.image.getWidth() * img2.image.getHeight();
    return img1Area > img2Area;
}

/**
 * Compare function to sort Rects by size - smallest first.
 */
bool compareRectsSmallestFirst(const Rect& rect1, const Rect& rect2)
{
    // returns true if rect1 comes before rect2
    int rect1Area = rect1.width * rect1.height;
    int rect2Area = rect2.width * rect2.height;
    return rect1Area < rect2Area;
}

///////////////////////////////////////////////////////////////////////////
// Rect class
///////////////////////////////////////////////////////////////////////////

Rect::Rect(int x, int y, int width, int height)
    : x(x)
    , y(y)
    , width(width)
    , height(height)
{
}

///////////////////////////////////////////////////////////////////////////
// TextureAtlasBuilder class
///////////////////////////////////////////////////////////////////////////

/**
 * Creates an empty TextureAtlasBuilder.
 */
TextureAtlasBuilder::TextureAtlasBuilder()
    : texWidth(0)
    , texHeight(0)
{
}

/**
 * Adds an image to the texture being constructed.
 */
void TextureAtlasBuilder::addImage(const NamedImage& namedImage)
{
    // Add some padding around the image
    int imageWidth = namedImage.image.getWidth() + 2 * atlasPadding;
    int imageHeight = namedImage.image.getHeight() + 2 * atlasPadding;

    // Store this image by its key for later retrieval
    imagesByKey.insert(std::make_pair(namedImage.name, &namedImage));

    // Ask the builder for an empty space
    Rect dest = findOrMakeEmptyRect(imageWidth, imageHeight);

    // Map this image to its destination Rectangle
    imagePlacements.insert(std::make_pair(namedImage.name, dest));
}

/**
 * Finds an empty Rect of the desired size.
 *
 * If no Rect matches this size exactly, an empty Rect will be subdivided.
 * If no Rect is big enough, the texture will be expanded.
 */
Rect TextureAtlasBuilder::findOrMakeEmptyRect(int reqWidth, int reqHeight)
{
    // Find the smallest rectangle that fits our required size
    std::sort(emptyRects.begin(), emptyRects.end(), compareRectsSmallestFirst);
    int rectIndex = findRectBiggerThan(emptyRects, reqWidth, reqHeight);

    // No free space - need to expand our texture!
    if (rectIndex == -1)
    {
        rectIndex = expandTextureToFitRect(reqWidth, reqHeight);
    }

    // Make a copy of our target rectangle
    Rect dest = emptyRects[rectIndex];

    // Remove this rectangle from the list of empties
    emptyRects.erase(emptyRects.begin() + rectIndex);

    // Trim the destination Rect to precisely match our required size
    Rect trimmedDest = Rect(dest.x, dest.y, reqWidth, reqHeight);

    // Split the leftover space from the destination Rect into new empties
    if (dest.width > reqWidth)
    {
        // Empty space to the right
        emptyRects.push_back(Rect(dest.x + reqWidth, dest.y, dest.width - reqWidth, reqHeight));
    }
    if (dest.height > reqHeight)
    {
        // Empty space below
        emptyRects.push_back(Rect(dest.x, dest.y + reqHeight, dest.width, dest.height - reqHeight));
    }

    // TODO: We could improve this by combining adjacent empty Rectangles
    // if their dimensions line up.

    return trimmedDest;
}

/**
 * Finds the smallest Rect greater than the given size.
 */
int TextureAtlasBuilder::findRectBiggerThan(  //
        const std::vector<Rect>& rects,
        int minWidth,
        int minHeight)
{
    int rectIndex = -1;
    for (size_t i = 0; i < rects.size(); i++)
    {
        auto const& rect = rects[i];
        if (rect.width >= minWidth && rect.height >= minHeight)
        {
            rectIndex = static_cast<int>(i);
            break;
        }
    }
    return rectIndex;
}

/**
 * Expands the TextureAtlas being constructed, to fit a Rect of the given
 * size.
 *
 * Returns the index of the newly-created Rect.
 */
int TextureAtlasBuilder::expandTextureToFitRect(int reqWidth, int reqHeight)
{
    // Remember the previous texture size
    int prevWidth = texWidth;
    int prevHeight = texHeight;

    // Expand our texture downwards
    texHeight += reqHeight;

    // Expand outwards as well if necessary
    if (texWidth < reqWidth)
    {
        texWidth = reqWidth;
    }

    // We now have space for the desired Rect
    emptyRects.push_back(Rect(0, prevHeight, reqWidth, reqHeight));

    // The Rect we just created is the one we want to return
    int rectIndex = static_cast<int>(emptyRects.size() - 1);

    // Expanding outwards creates empty space to the right of any
    // previously-added Rects
    if (texWidth > prevWidth && prevHeight > 0)
    {
        emptyRects.push_back(Rect(prevWidth, 0, texWidth - prevWidth, prevHeight));
    }

    // Our newly-created Rect may also have empty space to the right,
    // if it does not fill the image width
    if (reqWidth < texWidth)
    {
        emptyRects.push_back(Rect(reqWidth, prevHeight, texWidth - reqWidth, texHeight - prevHeight));
    }

    return rectIndex;
}

///////////////////////////////////////////////////////////////////////////
// End of classes
///////////////////////////////////////////////////////////////////////////

const Palette::Palette& getPaletteByName(const std::string& name)
{
    static const std::map<std::string, const Palette::Palette*> palettesByName = {
        { "game", &Palette::paletteGame },
        { "title", &Palette::paletteTitle },
        { "loading", &Palette::paletteLoading },
        { "menu", &Palette::paletteMenu },
        { "hire_troops", &Palette::paletteHireTroops },
    };

    auto it = palettesByName.find(name);
    if (it == palettesByName.end())
    {
        throw std::runtime_error("Unknown palette: " + name);
    }

    return *it->second;
}

/**
 * Writes an atlas definition to file.
 */
void writeAtlas(const std::string& filename, TextureAtlasBuilder& builder, const std::string& paletteName)
{
    // Open the file for writing
    std::ofstream atlasFile;
    atlasFile.open(filename);
    if (!atlasFile.is_open())
    {
        throw std::runtime_error("Failed to open atlas file for writing");
    }

    // Print the palette, so the game knows how to draw these images
    atlasFile << "palette " << paletteName << "\n";

    // Print each image placement
    for (auto const& kv : builder.imagePlacements)
    {
        const std::string& key = kv.first;
        const Rect& target = kv.second;
        atlasFile << key << " " << target.x + atlasPadding << " " << target.y + atlasPadding << " "
                  << target.width - (2 * atlasPadding) << " " << target.height - (2 * atlasPadding) << "\n";
    }

    atlasFile.close();
}

/** Gets the filename of the team color mask for the given image, e.g. "img_0001.tga" -> "img_0001_mask.tga". */
std::string getMaskFilename(const std::string& imageName)
{
    fs::path maskName = imageName;
    maskName.replace_extension();
    return maskName.string() + "_mask.tga";
}

std::vector<NamedImage> readDefinitionFile(const std::string& imageDir,
        const fs::path& path,
        bool loadMasks,
        bool& outAtlasMode,
        int& outPadding,
        std::string& outPaletteName,
        bool& outTeamColorMask)
{
    std::ifstream file(path);
    std::string line;

    int spriteWidth = -1;
    int spriteHeight = -1;

    std::vector<NamedImage> sprites;

    // Read metadata
    std::getline(file, line);
    std::istringstream header(line);
    std::string textureType;
    header >> textureType;

    bool atlasMode = false;
    int padding = 0;
    if (textureType == "atlas")
    {
        atlasMode = true;
    }
    else if (textureType == "spritesheet")
    {
        header >> padding;
    }
    else
    {
        throw std::runtime_error("Unknown texture type: " + textureType);
    }

    std::string paletteName = "game";
    bool teamColorMask = false;
    std::string option;
    while (header >> option)
    {
        if (option == "team_color_mask")
        {
            teamColorMask = true;
        }
        else
        {
            paletteName = option;
        }
    }

    // Pass metadata values back to the caller
    outAtlasMode = atlasMode;
    outPadding = padding;
    outPaletteName = paletteName;
    outTeamColorMask = teamColorMask;

    // Load all sprites from the definition file
    while (std::getline(file, line))
    {
        const std::string imageName = loadMasks ? getMaskFilename(line) : line;
        Image sprite = Image::readImage(imageDir + "\\" + imageName);

        if (atlasMode)
        {
            sprites.push_back({ imageName, std::move(sprite) });
        }
        else
        {

            // Set the sprite size based on the first sprite
            if (spriteWidth < 0)
            {
                spriteWidth = sprite.getWidth();
                spriteHeight = sprite.getHeight();
            }

            // Check dimensions against the expected sprite size
            if (sprite.getWidth() > spriteWidth || sprite.getHeight() > spriteHeight)
            {
                // Sprite too large
                throw std::runtime_error("Sprite is too large to fit!");
            }
            else if (sprite.getWidth() < spriteWidth || sprite.getHeight() < spriteHeight)
            {
                // Sprite too small
                Image resizedSprite = Image::createEmpty(spriteWidth, spriteHeight, 0xff);
                const int dstX = (spriteWidth - sprite.getWidth()) / 2;
                const int dstY = (spriteHeight - sprite.getHeight()) / 2;
                Image::copyImage(sprite, resizedSprite, dstX, dstY);
                sprites.push_back({ imageName, std::move(resizedSprite) });
            }
            else
            {
                // Sprite is ok!
                sprites.push_back({ imageName, std::move(sprite) });
            }
        }
    }

    return sprites;
}

void createTextureAtlas(const std::string& outputDir,
        const fs::path& definitionFilename,
        std::vector<NamedImage>& images,
        const std::string& paletteName)
{
    TextureAtlasBuilder builder;

    // Sort images (largest area first)
    std::sort(images.begin(), images.end(), compareImagesLargestFirst);

    // Find a suitable placement for each image
    for (auto const& img : images)
    {
        builder.addImage(img);
    }

    // Create the texture
    int texWidth = MathUtils::nextPowerOf2(builder.texWidth);
    int texHeight = MathUtils::nextPowerOf2(builder.texHeight);
    Image texture = Image::createEmpty(texWidth, texHeight, 0xff);

    // Copy each image onto the texture
    for (auto const& kv : builder.imagePlacements)
    {
        const std::string& key = kv.first;
        const Rect& target = kv.second;
        const Image& img = builder.imagesByKey.at(key)->image;
        Image::copyImage(img, texture, target.x + atlasPadding, target.y + atlasPadding);
    }

    // Save the final texture
    fs::path tgaFilename = definitionFilename;
    tgaFilename.replace_extension(".tga");
    std::cout << "Saving atlas texture: " << tgaFilename << " (" << texWidth << "x" << texHeight << ")\n";
    const std::string txFilename = outputDir + "\\" + tgaFilename.string();
    writeImage(texture, getPaletteByName(paletteName), txFilename);

    // Save the atlas definition
    fs::path atlasFilename = definitionFilename;
    atlasFilename.replace_extension(".atlas");
    const std::string altasFilename = outputDir + "\\" + atlasFilename.string();
    writeAtlas(altasFilename, builder, paletteName);
}

void createSpritesheetTexture(const std::string& outputDir,
        const fs::path& definitionFilename,
        const std::vector<NamedImage>& sprites,
        const Palette::Palette& palette,
        int padding)
{
    // For a spritesheet, all images are the same size
    const Image& anySprite = sprites[0].image;
    int spriteWidth = anySprite.getWidth();
    int spriteHeight = anySprite.getHeight();

    int paddedSpriteWidth = spriteWidth + 2 * padding;
    int paddedSpriteHeight = spriteHeight + 2 * padding;

    // Find the optimal texture size:
    // Start with a single long row of sprites, and keep splitting it until
    // we find a suitable size with minimal wasted space
    int combinedSpriteWidth = static_cast<int>(paddedSpriteWidth * sprites.size());
    int tmpWidth = MathUtils::nextPowerOf2(combinedSpriteWidth);
    int tmpHeight = paddedSpriteWidth;

    int area = tmpWidth * tmpHeight;
    int dataSize = combinedSpriteWidth * tmpHeight;
    int best = area - dataSize;

    int txWidth = tmpWidth;
    int txHeight = tmpHeight;

    while (tmpWidth > 256)
    {
        tmpWidth /= 2;
        tmpHeight *= 2;

        int newArea = tmpWidth * tmpHeight;
        int wastedSpace = newArea - dataSize;

        if (txWidth > maxTextureSize || wastedSpace < best)
        {
            best = wastedSpace;
            txWidth = tmpWidth;
            txHeight = tmpHeight;
        }
    }

    if (txWidth > maxTextureSize || txHeight > maxTextureSize)
    {
        std::cout << "Optimal size is " << txWidth << " x " << txHeight << "\n";
        throw std::runtime_error("Sprites will not fit!");
    }

    // Create an empty texture
    Image texture = Image::createEmpty(txWidth, txHeight, 0xff);
    int x = 0;
    int y = 0;

    // Draw the sprites to the texture
    for (auto const& namedImage : sprites)
    {
        const Image& sprite = namedImage.image;
        Image::copyImage(sprite, texture, x + padding, y + padding);

        x += paddedSpriteWidth;

        int remainingWidth = texture.getWidth() - x;
        if (remainingWidth < paddedSpriteWidth)
        {
            // Start a new row
            x = 0;
            y += paddedSpriteHeight;
        }
    }

    // Save the final texture
    fs::path tgaFilename = definitionFilename;
    tgaFilename.replace_extension(".tga");
    std::cout << "Saving spritesheet texture: " << tgaFilename << "\n";
    std::cout << "  >> size = " << txWidth << ", " << txHeight << "\n";
    const std::string filename = outputDir + "\\" + tgaFilename.string();
    writeImage(texture, palette, filename);
}

void buildTexture(const fs::path& definitionFile, const std::string& imageDir, const std::string& outputDir)
{
    std::cout << "Processing: " << definitionFile.filename() << "\n";

    // Read images
    bool atlasMode = false;
    int padding = 0;
    std::string paletteName;
    bool teamColorMask = false;
    std::vector<NamedImage> images = readDefinitionFile(imageDir,
            definitionFile,
            /* loadMasks = */ false,
            /* out */ atlasMode,
            /* out */ padding,
            /* out */ paletteName,
            /* out */ teamColorMask);

    // Create texture
    if (atlasMode)
    {
        createTextureAtlas(outputDir, definitionFile.filename(), images, paletteName);
    }
    else
    {
        createSpritesheetTexture(outputDir, definitionFile.filename(), images, getPaletteByName(paletteName), padding);

        if (teamColorMask)
        {
            // Build the mask spritesheet with the same layout, so that both textures share texture co-ordinates
            std::vector<NamedImage> masks = readDefinitionFile(imageDir,
                    definitionFile,
                    /* loadMasks = */ true,
                    /* out */ atlasMode,
                    /* out */ padding,
                    /* out */ paletteName,
                    /* out */ teamColorMask);
            const fs::path maskDefinitionFilename = definitionFile.stem().string() + "_mask.def";
            createSpritesheetTexture(outputDir, maskDefinitionFilename, masks, getPaletteByName(paletteName), padding);
        }
    }
}

BuildResult buildTextures(const std::string& definitionsDir, const std::string& imageDir, const std::string& outputDir)
{
    BuildResult result;

    // For each definition file in the given directory...
    for (const fs::directory_entry& entry : fs::directory_iterator(definitionsDir))
    {
        if (entry.is_directory())
        {
            continue;
        }

        const fs::path path = entry.path();
        try
        {
            buildTexture(path, imageDir, outputDir);
            ++result.numBuilt;
        }
        catch (const std::runtime_error& e)
        {
            std::cout << e.what() << "\n";
            std::cout << "Skipping file: " << path.filename() << "\n";
            ++result.numFailed;
        }
    }

    return result;
}

}}  // namespace Rival::Setup
