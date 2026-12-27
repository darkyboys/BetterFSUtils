
#include "sandbox.hh"
#include <filesystem>
#include <iostream>
#include <string>

namespace fs = std::filesystem;

int main(int argc, char** argv)
{
    fs::create_directories(
        sandbox::expand_path("~/.local/share/openutilsmcp/workspace")
    );

    if (!fs::is_directory(sandbox::expand_path("~/.local/share/openutilsmcp/workspace"))){
        std::cout << "The workspace directory could not be created. Cannot perform move :(\n";
        return 1;
    }

    sandbox::sandbox("~/.local/share/openutilsmcp/workspace");

    char usage[] = R"(
`move` moves or renames a file or folder.

Usage:
    move source destination

Rest of the arguments are ignored.
    )";

    if (argc == 1 || std::string(argv[1]) == "-d"){
        std::cout << usage;
        return 0;
    }

    if (argc < 3){
        std::cout << "Error: Source and destination are required.\n";
        return 1;
    }

    if (argc > 3){
        std::cout << "Warning: Ignoring unnecessary arguments.\n";
    }

    try {
        fs::path source = argv[1];
        fs::path destination = argv[2];

        if (!fs::exists(source)){
            std::cout << "Error: Source does not exist.\n";
            return 1;
        }

        if (fs::exists(destination)){
            std::cout << "Error: Destination already exists.\n";
            return 1;
        }

        if (!destination.parent_path().empty()){
            fs::create_directories(destination.parent_path());
        }

        fs::rename(source, destination);

        std::cout << "Successfully moved "
                  << source << " to " << destination << '\n';
    }
    catch(const fs::filesystem_error& err){
        std::cout << "Encountered a " << err.what()
                  << "\nCould not move the file/folder.\n";
        return 1;
    }

    return 0;
}
