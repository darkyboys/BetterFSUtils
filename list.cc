
#include "sandbox.hh"
#include <filesystem>
#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <algorithm>

namespace fs = std::filesystem;

void listDirectory(
    const fs::path& path,
    bool show_hidden,
    bool long_format
)
{
    if (!fs::exists(path)){
        std::cout << "Error: The specified path does not exist.\n";
        return;
    }

    if (!fs::is_directory(path)){
        std::cout << "[FILE] " << path.filename().string() << '\n';
        return;
    }

    std::vector<fs::directory_entry> entries;

    for (const auto& entry : fs::directory_iterator(path))
    {
        std::string name = entry.path().filename().string();

        if (!show_hidden && !name.empty() && name[0] == '.')
            continue;

        entries.push_back(entry);
    }

    std::sort(
        entries.begin(),
        entries.end(),
        [](const fs::directory_entry& a, const fs::directory_entry& b)
        {
            return a.path().filename().string() <
                   b.path().filename().string();
        }
    );

    if (show_hidden){
        std::cout << "[DIR]  .\n";
        std::cout << "[DIR]  ..\n";
    }

    for (const auto& entry : entries)
    {
        std::string name = entry.path().filename().string();

        std::error_code ec;

        bool is_symlink = entry.is_symlink(ec);
        bool is_directory = entry.is_directory(ec);
        bool is_file = entry.is_regular_file(ec);

        std::string label =
            is_symlink ? "[LINK]" :
            is_directory ? "[DIR] " :
            is_file ? "[FILE]" : "[OTHER]";

        if (long_format)
        {
            std::string size = "-";

            if (is_file)
            {
                auto file_size = entry.file_size(ec);

                if (!ec)
                    size = std::to_string(file_size) + " B";
            }

            std::cout << label << " "
                      << size << "\t"
                      << name << '\n';
        }
        else
        {
            std::cout << label << " "
                      << name << '\n';
        }
    }
}

int main(
    int argc,
    char** argv
){
    std::filesystem::create_directories(
        sandbox::expand_path(
            "~/.local/share/openutilsmcp/workspace"
        )
    );

    if (
        not std::filesystem::is_directory(sandbox::expand_path("~/.local/share/openutilsmcp/workspace"))
    ){
        std::cout << "The workspace directory could not be created. Can not perform list :(\n";
        return 1;
    }

    sandbox::sandbox("~/.local/share/openutilsmcp/workspace");

    char usage[] = R"(
`list` is a tool which allows listing files and folders in a directory, similar to ls.

Usage:
    list [options] [path]

Options:
    -a      Show hidden files and folders.
    -A      Show hidden files, excluding . and ..
    -l      Show detailed listing with file sizes.
    -al     Combine -a and -l.
    -la     Combine -l and -a.
    -d      Show this usage guide.

If no path is provided, the current working directory is listed.
Rest of unnecessary arguments are ignored.
    )";

    if (argc == 1){
        listDirectory(".", false, false);
        return 0;
    }

    if (std::string(argv[1]) == "-d"){
        std::cout << usage;
        return 0;
    }

    bool show_hidden = false;
    bool show_dot_entries = true;
    bool long_format = false;

    std::string arg = ".";

    bool path_found = false;

    for (int i = 1; i < argc; i++)
    {
        std::string current = argv[i];

        if (current == "-a"){
            show_hidden = true;
            show_dot_entries = true;
        }
        else if (current == "-A"){
            show_hidden = true;
            show_dot_entries = false;
        }
        else if (current == "-l"){
            long_format = true;
        }
        else if (
            current.size() > 1 &&
            current[0] == '-'
        ){
            bool valid = true;

            for (size_t j = 1; j < current.size(); j++)
            {
                if (current[j] == 'a'){
                    show_hidden = true;
                    show_dot_entries = true;
                }
                else if (current[j] == 'A'){
                    show_hidden = true;
                    show_dot_entries = false;
                }
                else if (current[j] == 'l'){
                    long_format = true;
                }
                else {
                    valid = false;
                    break;
                }
            }

            if (!valid){
                std::cout << "Warning: Unknown option " << current << ". Ignoring it.\n";
            }
        }
        else {
            if (!path_found){
                arg = current;
                path_found = true;
            }
            else {
                std::cout << "Warning: Ignoring unnecessary argument "
                          << current << ".\n";
            }
        }
    }

    try {
        listDirectory(
            arg,
            show_hidden,
            long_format
        );

        if (show_hidden && !show_dot_entries){
            // -A excludes . and .., already handled by directory_iterator.
        }
    }
    catch(std::filesystem::filesystem_error& err){
        std::cout << "Encountered a " << err.what()
                  << "\nCould not list the directory.\n";
        return 1;
    }
    catch(...){
        std::cout << "Error: Could not list the directory for some reasons.\n";
        return 1;
    }

    return 0;
}
