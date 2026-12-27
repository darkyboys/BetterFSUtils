
#include "sandbox.hh"
#include <filesystem>
#include <iostream>
#include <string>

namespace fs = std::filesystem;

void findEntries(const fs::path& path, const std::string& query)
{
    if (!fs::exists(path)){
        std::cout << "Error: Path does not exist.\n";
        return;
    }

    auto check = [&](const fs::path& entry)
    {
        if (entry.filename().string().find(query) != std::string::npos)
        {
            std::error_code ec;

            std::string label =
                fs::is_symlink(entry, ec) ? "[LINK]" :
                fs::is_directory(entry, ec) ? "[DIR] " :
                fs::is_regular_file(entry, ec) ? "[FILE]" :
                "[OTHER]";

            std::cout << label << " "
                      << entry.string() << '\n';
        }
    };

    if (fs::is_regular_file(path)){
        check(path);
        return;
    }

    if (!fs::is_directory(path)){
        std::cout << "Error: Invalid search path.\n";
        return;
    }

    check(path);

    for (const auto& entry :
         fs::recursive_directory_iterator(
             path,
             fs::directory_options::skip_permission_denied
         ))
    {
        check(entry.path());
    }
}

int main(int argc, char** argv)
{
    fs::create_directories(
        sandbox::expand_path("~/.local/share/openutilsmcp/workspace")
    );

    if (!fs::is_directory(sandbox::expand_path("~/.local/share/openutilsmcp/workspace"))){
        std::cout << "The workspace directory could not be created. Cannot perform find :(\n";
        return 1;
    }

    sandbox::sandbox("~/.local/share/openutilsmcp/workspace");

    char usage[] = R"(
`find` finds files and folders by name.

Usage:
    find query [path]

If path is omitted, the current directory is searched recursively.
Matching is case-sensitive and uses substring matching.
Rest of the arguments are ignored.
    )";

    if (argc == 1 || std::string(argv[1]) == "-d"){
        std::cout << usage;
        return 0;
    }

    if (argc > 3){
        std::cout << "Warning: Ignoring unnecessary arguments.\n";
    }

    std::string query = argv[1];
    fs::path path = argc >= 3 ? argv[2] : ".";

    try {
        findEntries(path, query);
    }
    catch(const fs::filesystem_error& err){
        std::cout << "Encountered a " << err.what()
                  << "\nCould not find the requested entries.\n";
        return 1;
    }

    return 0;
}
