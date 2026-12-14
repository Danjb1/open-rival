#pragma once

#include <filesystem>
#include <string>
#include <unordered_map>
#include <vector>

#include "gfx/Image.h"
#include "gfx/Palette.h"

namespace fs = std::filesystem;

namespace Rival { namespace Setup {

///////////////////////////////////////////////////////////////////////////////
// NamedImage struct
///////////////////////////////////////////////////////////////////////////////

struct NamedImage
{
    std::string name;
    Image image;

    // Wraps an Image by moving it into this NamedImage
    NamedImage(const std::string& name, Image&& image)
        : name(name)
        , image(std::move(image))
    {
    }
};

///////////////////////////////////////////////////////////////////////////////
// Rect class
///////////////////////////////////////////////////////////////////////////////

struct Rect
{
    int x;
    int y;
    int width;
    int height;

    Rect(int x, int y, int width, int height);
};

///////////////////////////////////////////////////////////////////////////////
// TextureAtlasBuilder class
///////////////////////////////////////////////////////////////////////////////

class TextureAtlasBuilder
{
public:
    std::unordered_map<std::string, const NamedImage*> imagesByKey;
    std::unordered_map<std::string, Rect> imagePlacements;
    std::vector<Rect> emptyRects;
    int texWidth;
    int texHeight;

    TextureAtlasBuilder();

    void addImage(const NamedImage& img);

private:
    Rect findOrMakeEmptyRect(int reqWidth, int reqHeight);

    int findRectBiggerThan(const std::vector<Rect>& rects, int minWidth, int minHeight);

    int expandTextureToFitRect(int reqWidth, int reqHeight);
};

///////////////////////////////////////////////////////////////////////////////
// BuildResult struct
///////////////////////////////////////////////////////////////////////////////

struct BuildResult
{
    int numBuilt = 0;
    int numFailed = 0;
};

///////////////////////////////////////////////////////////////////////////////
// End of classes
///////////////////////////////////////////////////////////////////////////////

/** Builds a texture for each definition in the given directory.
 *
 * The first line of each definition file describes the texture, and must be one of:
 *   atlas [<PALETTE>]
 *   spritesheet <PADDING> [<PALETTE>] [team_color_mask]
 *
 * PALETTE is the palette the images use (game, title, loading, menu or hire_troops), and defaults to game.
 * Each subsequent line is the filename of an image to include.
 *
 * If team_color_mask is present, a second spritesheet ("NAME_mask.tga") is built from each image's team color mask
 * ("IMAGE_mask.tga"), as written by the image extractor.
 *
 * Any definitions that fail to build are skipped. */
BuildResult buildTextures(const std::string& definitionsDir, const std::string& imageDir, const std::string& outputDir);

/** Builds a texture from a single definition file (see buildTextures for the format).
 * Throws a std::runtime_error on failure. */
void buildTexture(const fs::path& definitionFile, const std::string& imageDir, const std::string& outputDir);

const Palette::Palette& getPaletteByName(const std::string& name);

/** Reads a definition file, and loads its images.
 * If `loadMasks` is true, the team color mask for each image is loaded instead of the image itself. */
std::vector<NamedImage> readDefinitionFile(const std::string& imageDir,
        const fs::path& path,
        bool loadMasks,
        bool& outAtlasMode,
        int& outPadding,
        std::string& outPaletteName,
        bool& outTeamColorMask);

void createTextureAtlas(const std::string& imageDir,
        const fs::path& definitionFilename,
        std::vector<NamedImage>& images,
        const std::string& paletteName);

void createSpritesheetTexture(const std::string& imageDir,
        const fs::path& definitionFilename,
        const std::vector<NamedImage>& sprites,
        const Palette::Palette& palette,
        int padding);

}}  // namespace Rival::Setup
