
#include "sandbox.hh"
#include <filesystem>
#include <iostream>
#include <string>
#include <chrono>

namespace fs = std::filesystem;

int main(int argc, char** argv)
{
    fs::create_directories(
        sandbox::expand_path("~/.local/share/openutilsmcp/workspace")
    );

    if (!fs::is_directory(sandbox::expand_path("~/.local/share/openutilsmcp/workspace"))){
        std::cout << "The workspace directory could not be created. Cannot perform stat :(\n";
        return 1;
    }

    sandbox::sandbox("~/.local/share/openutilsmcp/workspace");

    char usage[] = R"(
`stat` displays metadata about a file or folder.

Usage:
    stat path

Displays type, size, filename, extension and modification time.
Rest of the arguments are ignored.
    )";

    if (argc == 1 || std::string(argv[1]) == "-d"){
        std::cout << usage;
        return 0;
    }

    if (argc > 2){
        std::cout << "Warning: Ignoring unnecessary arguments.\n";
    }

    fs::path path = argv[1];

    try {
        if (!fs::exists(path)){
            std::cout << "Error: Path does not exist.\n";
            return 1;
        }

        std::error_code ec;

        bool symlink = fs::is_symlink(path, ec);
        bool directory = fs::is_directory(path, ec);
        bool regular = fs::is_regular_file(path, ec);

        std::cout << "Path: " << path << '\n';

        std::cout << "Name: "
                  << path.filename().string() << '\n';

        std::cout << "Type: "
                  << (symlink ? "Symbolic Link" :
                      directory ? "Directory" :
                      regular ? "Regular File" :
                      "Other") << '\n';

        if (regular){
            auto size = fs::file_size(path, ec);

            if (!ec)
                std::cout << "Size: " << size << " bytes\n";
        }

        std::cout << "Extension: "
                  << (path.has_extension()
                      ? path.extension().string()
                      : "(none)") << '\n';

        auto modified = fs::last_write_time(path, ec);

        if (!ec){
            std::cout << "Last Modified: "
                      << modified.time_since_epoch().count()
                      << " filesystem clock ticks\n";
        }

        auto permissions = fs::status(path, ec).permissions();

        if (!ec){
            using P = fs::perms;

            std::cout << "Permissions: ";

            std::cout
                << ((permissions & P::owner_read) != P::none ? "r" : "-")
                << ((permissions & P::owner_write) != P::none ? "w" : "-")
                << ((permissions & P::owner_exec) != P::none ? "x" : "-")
                << ((permissions & P::group_read) != P::none ? "r" : "-")
                << ((permissions & P::group_write) != P::none ? "w" : "-")
                << ((permissions & P::group_exec) != P::none ? "x" : "-")
                << ((permissions & P::others_read) != P::none ? "r" : "-")
                << ((permissions & P::others_write) != P::none ? "w" : "-")
                << ((permissions & P::others_exec) != P::none ? "x" : "-")
                << '\n';
        }
    }
    catch(const fs::filesystem_error& err){
        std::cout << "Encountered a " << err.what()
                  << "\nCould not inspect the path.\n";
        return 1;
    }

    return 0;
}
