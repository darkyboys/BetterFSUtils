#include "sandbox.hh"

#include <filesystem>
#include <iostream>
#include <string>

namespace fs = std::filesystem;

void printTree(const fs::path& path)
{
    if (!fs::exists(path))
    {
        std::cout << "Error: Path does not exist.\n";
        return;
    }

    if (!fs::is_directory(path))
    {
        std::cout << "[FILE] " << path.filename().string() << '\n';
        return;
    }

    std::cout << path.string() << '\n';

    fs::recursive_directory_iterator it(
        path,
        fs::directory_options::skip_permission_denied
    );

    fs::recursive_directory_iterator end;

    while (it != end)
    {
        const auto& entry = *it;
        auto depth = it.depth();

        std::cout << std::string(
            static_cast<size_t>(depth + 1) * 4, ' '
        );

        std::error_code ec;

        bool symlink = entry.is_symlink(ec);
        bool directory = entry.is_directory(ec);
        bool regular = entry.is_regular_file(ec);

        std::string label =
            symlink ? "[LINK]" :
            directory ? "[DIR] " :
            regular ? "[FILE]" : "[OTHER]";

        std::cout << label << " "
                  << entry.path().filename().string()
                  << '\n';

        ++it;
    }
}

int main(int argc, char* argv[])
{
    try
    {
        std::filesystem::create_directories(
            sandbox::expand_path(
                "~/.local/share/openutilsmcp/workspace"
            )
        );

        if (!std::filesystem::is_directory(
            sandbox::expand_path(
                "~/.local/share/openutilsmcp/workspace"
            )
        ))
        {
            std::cerr << "Error: Workspace is not a directory.\n";
            return 1;
        }

        sandbox::sandbox(
            "~/.local/share/openutilsmcp/workspace"
        );

        if (argc < 2)
        {
            std::cout << "Usage: tree <path>\n";
            return 1;
        }

        if (std::string(argv[1]) == "-d")
        {
            std::cout << "Usage: tree <path>\n";
            std::cout << "Display files and directories recursively.\n";
            return 0;
        }

        if (argc > 2)
        {
            std::cerr << "Warning: Extra arguments will be ignored.\n";
        }

        fs::path path = sandbox::expand_path(argv[1]);

        printTree(path);
    }
    catch (const fs::filesystem_error& e)
    {
        std::cerr << "Filesystem error: " << e.what() << '\n';
        return 1;
    }
    catch (const std::exception& e)
    {
        std::cerr << "Error: " << e.what() << '\n';
        return 1;
    }

    return 0;
}