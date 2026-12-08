#include <filesystem>
#include <iostream>
#include <stdexcept>

#include "setup-utils.h"
#include "texture-builder.h"

using namespace Rival::Setup;

int main(int argc, char* argv[])
{
    // Expected:
    // texture-builder.exe DEFINITIONS_DIR
    // texture-builder.exe DEFINITION_FILE

    // Check arg count
    if (argc < 2)
    {
        std::cout << "No directory or definition file provided\n";
        return -1;
    }
    else if (argc > 2)
    {
        std::cout << "Too many arguments\n";
        return -1;
    }

    // Read parameters
    const fs::path definitionsPath = argv[1];
    if (!fs::exists(definitionsPath))
    {
        std::cout << "Not found: " << definitionsPath << "\n";
        return -1;
    }

    // Create the "textures" directory
    if (!createDirectory("textures"))
    {
        std::cout << "Could not create \"textures\" directory\n";
        return -1;
    }

    if (fs::is_directory(definitionsPath))
    {
        buildTextures(definitionsPath.string(), "images", "textures");
        return 0;
    }

    try
    {
        buildTexture(definitionsPath, "images", "textures");
    }
    catch (const std::runtime_error& e)
    {
        std::cout << e.what() << "\n";
        return -1;
    }

    return 0;
}
