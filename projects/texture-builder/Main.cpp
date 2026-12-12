#include <cstdlib>
#include <exception>
#include <filesystem>
#include <iostream>
#include <optional>
#include <stdexcept>
#include <string>
#include <system_error>
#include <vector>

#include "texture-builder.h"

using namespace Rival::Setup;

struct Options
{
    bool showHelp = false;
    bool interactive = false;
    fs::path imagesDir;
    fs::path definitionsPath;
    fs::path outputDir = "textures";
};

void printUsage(std::ostream& out)
{
    out << "Builds textures from individual indexed TGA images.\n"
           "\n"
           "Usage:\n"
           "  texture-builder [-o OUTPUT_DIR] IMAGES_DIR DEFINITIONS\n"
           "  texture-builder [-o OUTPUT_DIR] --interactive\n"
           "\n"
           "Arguments:\n"
           "  IMAGES_DIR               Directory containing the source images\n"
           "  DEFINITIONS              Definition file, or a directory of definition files\n"
           "\n"
           "Options:\n"
           "  -o, --output OUTPUT_DIR  Where to save the textures (default: textures)\n"
           "  -i, --interactive        Prompt for the images and definitions\n"
           "  -h, --help               Show this message\n";
}

/** Parses the command-line arguments.
 * Throws a std::runtime_error if they are invalid. */
Options parseArgs(const std::vector<std::string>& args)
{
    Options options;
    std::vector<std::string> paths;

    for (size_t i = 0; i < args.size(); ++i)
    {
        const std::string& arg = args[i];
        if (arg == "-h" || arg == "--help")
        {
            options.showHelp = true;
            return options;
        }
        else if (arg == "-i" || arg == "--interactive")
        {
            options.interactive = true;
        }
        else if (arg == "-o" || arg == "--output")
        {
            ++i;
            if (i >= args.size() || args[i].empty())
            {
                throw std::runtime_error("Missing directory after " + arg);
            }
            options.outputDir = args[i];
        }
        else if (arg.starts_with("-"))
        {
            throw std::runtime_error("Unknown option: " + arg);
        }
        else
        {
            paths.push_back(arg);
        }
    }

    if (options.interactive)
    {
        if (!paths.empty())
        {
            throw std::runtime_error("Unexpected argument in interactive mode: " + paths[0]);
        }
        return options;
    }

    if (paths.size() != 2)
    {
        throw std::runtime_error("Expected IMAGES_DIR and DEFINITIONS");
    }

    options.imagesDir = paths[0];
    options.definitionsPath = paths[1];
    return options;
}

/** Returns a description of the problem, if any. */
std::optional<std::string> validateImagesDir(const fs::path& path)
{
    std::error_code error;
    if (!fs::is_directory(path, error))
    {
        return "Images directory not found: " + path.string();
    }
    return std::nullopt;
}

/** Returns a description of the problem, if any. */
std::optional<std::string> validateDefinitionsPath(const fs::path& path)
{
    std::error_code error;
    if (!fs::exists(path, error))
    {
        return "Definition file or directory not found: " + path.string();
    }
    return std::nullopt;
}

/** Prompts the user until they enter a valid path. */
fs::path promptForPath(const std::string& prompt, std::optional<std::string> (*validate)(const fs::path&))
{
    while (true)
    {
        std::cout << prompt << ": " << std::flush;

        std::string line;
        if (!std::getline(std::cin, line))
        {
            throw std::runtime_error("No input provided");
        }

        // Paths are wrapped in quotes if they are dragged into the console, or copied from Explorer
        const std::string charsToTrim = " \t\r\"";
        const size_t start = line.find_first_not_of(charsToTrim);
        if (start == std::string::npos)
        {
            continue;
        }
        const size_t end = line.find_last_not_of(charsToTrim);
        const fs::path path = line.substr(start, end - start + 1);

        const std::optional<std::string> problem = validate(path);
        if (!problem)
        {
            return path;
        }
        std::cout << *problem << "\n";
    }
}

void createOutputDir(const fs::path& outputDir)
{
    std::error_code error;
    fs::create_directories(outputDir, error);
    if (!fs::is_directory(outputDir, error))
    {
        throw std::runtime_error("Could not create output directory: " + outputDir.string());
    }
}

/** Builds the requested textures.
 * Returns true if every texture was built successfully. */
bool run(const Options& options)
{
    createOutputDir(options.outputDir);

    BuildResult result;
    if (fs::is_directory(options.definitionsPath))
    {
        result =
                buildTextures(options.definitionsPath.string(), options.imagesDir.string(), options.outputDir.string());
        if (result.numBuilt + result.numFailed == 0)
        {
            throw std::runtime_error("No definition files found in: " + options.definitionsPath.string());
        }
    }
    else
    {
        buildTexture(options.definitionsPath, options.imagesDir.string(), options.outputDir.string());
        result.numBuilt = 1;
    }

    std::cout << "\nTextures built: " << result.numBuilt << "\n";
    if (result.numFailed > 0)
    {
        std::cout << "Definitions skipped due to errors: " << result.numFailed << "\n";
    }
    if (result.numBuilt > 0)
    {
        std::cout << "Output directory: " << fs::absolute(options.outputDir).string() << "\n";
    }

    return result.numFailed == 0;
}

int main(int argc, char* argv[])
{
    Options options;

    try
    {
        options = parseArgs(std::vector<std::string>(argv + 1, argv + argc));

        if (options.showHelp)
        {
            printUsage(std::cout);
            return EXIT_SUCCESS;
        }

        if (!options.interactive)
        {
            for (const auto& problem :
                    { validateImagesDir(options.imagesDir), validateDefinitionsPath(options.definitionsPath) })
            {
                if (problem)
                {
                    throw std::runtime_error(*problem);
                }
            }
        }
    }
    catch (const std::runtime_error& e)
    {
        std::cerr << "Error: " << e.what() << "\n\n";
        printUsage(std::cerr);
        return EXIT_FAILURE;
    }

    try
    {
        if (options.interactive)
        {
            options.imagesDir = promptForPath("Images directory", validateImagesDir);
            options.definitionsPath = promptForPath("Definition file or directory", validateDefinitionsPath);
        }

        return run(options) ? EXIT_SUCCESS : EXIT_FAILURE;
    }
    catch (const std::exception& e)
    {
        std::cerr << "Error: " << e.what() << "\n";
        return EXIT_FAILURE;
    }
}
