#include "face_extractor.hpp"

#include <exception>
#include <iostream>
#include <string>

namespace
{

    void printUsage(const std::string &programName)
    {
        std::cout
            << "Usage:\n"
            << "  " << programName << " [frames_dir] [output_dir] [cascade_xml]\n\n"
            << "Defaults:\n"
            << "  frames_dir   = frames\n"
            << "  output_dir   = output\n"
            << "  cascade_xml  = haarcascade_frontalface_default.xml\n";
    }

} // namespace

int main(int argc, char *argv[])
{
    try
    {
        AppConfig config;
        config.framesDir = "frames";
        config.outputDir = "output";
        config.cascadePath = "haarcascade_frontalface_default.xml";

        if (argc > 1)
        {
            const std::string firstArg = argv[1];
            if (firstArg == "-h" || firstArg == "--help")
            {
                printUsage(argv[0]);
                return 0;
            }
            config.framesDir = argv[1];
        }
        if (argc > 2)
        {
            config.outputDir = argv[2];
        }
        if (argc > 3)
        {
            config.cascadePath = argv[3];
        }
        if (argc > 4)
        {
            std::cerr << "Error: too many arguments.\n\n";
            printUsage(argv[0]);
            return 1;
        }

        FaceExtractor extractor(std::move(config));
        extractor.run();

        std::cout << "Face extraction completed successfully.\n";
        return 0;
    }
    catch (const std::exception &ex)
    {
        std::cerr << "Fatal error: " << ex.what() << "\n";
        return 1;
    }
}
