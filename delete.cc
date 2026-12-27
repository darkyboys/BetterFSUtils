#include "sandbox.hh"
#include <cstdio>
#include <filesystem>
#include <iostream>
#include <fstream>
#include <string>


bool removePath(const std::filesystem::path& input)
{
    namespace fs = std::filesystem;
    std::string raw = input.string();

    // Detect trailing /*
    bool contents_only =
        raw.size() >= 2 &&
        raw.substr(raw.size() - 2) == "/*";

    fs::path target = contents_only
        ? fs::path(raw.substr(0, raw.size() - 2))
        : input;

    if (target.empty())
        return false;

    std::error_code ec;

    if (!fs::exists(target, ec))
        return !ec;

    if (contents_only)
    {
        if (!fs::is_directory(target, ec) || ec)
            return false;

        for (const auto& entry : fs::directory_iterator(target))
        {
            fs::remove_all(entry.path(), ec);

            if (ec)
                return false;
        }

        return true;
    }

    fs::remove_all(target, ec);

    return !ec;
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
        std::cout << "The workspace directory could not be created. Can not perform read :(\n";
        return 1;
    }

    sandbox::sandbox("~/.local/share/openutilsmcp/workspace");

    char usage[] = R"(
`delete` is a tool which allows deleting a file or a folder by giving it's path. It only takes one argument either -d to show this usage guide or the path to the file/folder you want to delete. Rest of the arguments are completely ignored.
    )";

    if (argc == 1){
        std::cout << usage;
        return 0;
    }
    if (argc > 2){
        std::cout << "Warning: Ignoring all the arguments after "<<argv[1]<<". This is not harmful. delete will still delete the file/folder or give the usage description.\n";
    }

    std::string arg = argv[1];

    if (arg == "-d"){
        std::cout << usage;
        return 0;
    }
    
    try {
        removePath(arg);
    }
    catch(std::filesystem::filesystem_error& err){
        std::cout << "Encountered a " << err.what() << "\nCould not delete the file/folder." << '\n';
        return 1;
    }

    std::cout << "Deleted the file/folder.\n";

    return 0;
}