
#include "sandbox.hh"
#include <filesystem>
#include <iostream>
#include <fstream>
#include <string>

namespace fs = std::filesystem;

void searchFile(const fs::path& path, const std::string& query)
{
    std::ifstream file(path);

    if (!file.is_open())
        return;

    std::string line;
    size_t line_number = 0;

    while (std::getline(file, line))
    {
        ++line_number;

        if (line.find(query) != std::string::npos)
        {
            std::cout << path.string()
                      << ":" << line_number
                      << ": " << line << '\n';
        }
    }
}

int main(int argc, char** argv)
{
    fs::create_directories(
        sandbox::expand_path("~/.local/share/openutilsmcp/workspace")
    );

    if (!fs::is_directory(sandbox::expand_path("~/.local/share/openutilsmcp/workspace"))){
        std::cout << "The workspace directory could not be created. Cannot perform search :(\n";
        return 1;
    }

    sandbox::sandbox("~/.local/share/openutilsmcp/workspace");

    char usage[] = R"(
`search` searches for text inside files.

Usage:
    search query [path]

If path is omitted, the current directory is searched recursively.
Rest of the arguments are ignored.
    )";

    if (argc == 1 || std::string(argv[1]) == "-d"){
        std::cout << usage;
        return 0;
    }

    if (argc < 2){
        std::cout << usage;
        return 1;
    }

    if (argc > 3){
        std::cout << "Warning: Ignoring unnecessary arguments.\n";
    }

    std::string query = argv[1];
    fs::path path = argc >= 3 ? argv[2] : ".";

    try {
        if (!fs::exists(path)){
            std::cout << "Error: Path does not exist.\n";
            return 1;
        }

        if (fs::is_regular_file(path)){
            searchFile(path, query);
        }
        else if (fs::is_directory(path)){
            for (const auto& entry :
                 fs::recursive_directory_iterator(
                     path,
                     fs::directory_options::skip_permission_denied
                 ))
            {
                if (entry.is_regular_file()){
                    searchFile(entry.path(), query);
                }
            }
        }
        else {
            std::cout << "Error: Invalid search path.\n";
            return 1;
        }
    }
    catch(const fs::filesystem_error& err){
        std::cout << "Encountered a " << err.what()
                  << "\nCould not search the files.\n";
        return 1;
    }

    return 0;
}
