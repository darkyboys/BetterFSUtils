
#include "sandbox.hh"
#include <filesystem>
#include <iostream>
#include <fstream>
#include <string>

void createFolder(const std::filesystem::path& path)
{
    // Create directory and all missing parent directories
    std::filesystem::create_directories(path);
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
`create_folder` is a tool which allows creating a folder by giving its path. It automatically creates all missing parent and nested directories. It only takes one argument either -d to show this usage guide or the path to the folder you want to create. Rest of the arguments are completely ignored.
    )";

    if (argc == 1){
        std::cout << usage;
        return 0;
    }

    if (argc > 2){
        std::cout << "Warning: Ignoring all the arguments after "<<argv[1]<<". This is not harmful. create_folder will still create the folder or give the usage description.\n";
    }

    std::string arg = argv[1];

    if (arg == "-d"){
        std::cout << usage;
        return 0;
    }

    try {
        createFolder(arg);
    }
    catch(std::filesystem::filesystem_error& err){
        std::cout << "Encountered a " << err.what() << "\nCould not create the folder." << '\n';
        return 1;
    }
    catch(...){
        goto err;
    }

    if (not std::filesystem::is_directory(arg)){
        err:
        std::cout << "Error: Could not create the folder for some reasons.\n";
        return 1;
    }

    std::cout << "Created the folder.\n";

    return 0;
}
