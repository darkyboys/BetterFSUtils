#include "sandbox.hh"
#include <filesystem>
#include <iostream>
#include <fstream>
#include <string>

void createFile(const std::filesystem::path& path)
{
    // Create parent directories only if a parent exists
    if (!path.parent_path().empty())
        std::filesystem::create_directories(path.parent_path());

    // Create file only if it doesn't exist
    if (!std::filesystem::exists(path))
    {
        std::ofstream file(path);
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
        std::cout << "The workspace directory could not be created. Can not perform read :(\n";
        return 1;
    }

    sandbox::sandbox("~/.local/share/openutilsmcp/workspace");

    char usage[] = R"(
`create_file` is a tool which allows creating a file by giving it's file path. It only takes one argument either -d to show this usage guide or the path to the file you want to create. Rest of the arguments are completely ignored.
    )";

    if (argc == 1){
        std::cout << usage;
        return 0;
    }
    if (argc > 2){
        std::cout << "Warning: Ignoring all the arguments after "<<argv[1]<<". This is not harmful. create will still create the file or give the usage description.\n";
    }

    std::string arg = argv[1];

    if (arg == "-d"){
        std::cout << usage;
        return 0;
    }
    
    try {
        createFile(arg);
    }
    catch(std::filesystem::filesystem_error& err){
        std::cout << "Encountered a " << err.what() << "\nCould not create the file." << '\n';
        return 1;
    }
    catch(...){
        goto err;
    }

    if (not std::filesystem::is_regular_file(arg)){
        err:
        std::cout << "Error: Could not create the file for some reasons.\n";
        return 1;
    }

    std::cout << "created the file.\n";

    return 0;
}