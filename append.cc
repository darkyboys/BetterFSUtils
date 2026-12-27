#include "sandbox.hh"
#include <filesystem>
#include <iostream>
#include <fstream>
#include <string>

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
        std::cout << "The workspace directory could not be created. Can not perform append :(\n";
        return 1;
    }

    sandbox::sandbox("~/.local/share/openutilsmcp/workspace");

    char usage[] = R"(
`append` is a tool which allows appending content to a file by giving its file path and content. It takes two arguments: the file path and its content. If content isn't provided, it creates an empty file instead. Rest of the arguments are ignored.
    )";

    if (argc == 1){
        std::cout << usage;
        return 0;
    }

    std::string arg = argv[1];

    if (arg == "-d"){
        std::cout << usage;
        return 0;
    }

    if (argc == 2){
        std::cout << "Warning: No content provided. Creating an empty file only if it doesn't exist. Consider using the create_file tool instead, as it is slightly faster overall for creating files.\n";
    }

    if (argc > 3){
        std::cout << "Warning: Ignoring all arguments after the file path and content.\n";
    }

    std::filesystem::path path = arg;

    try {
        if (not path.parent_path().empty()){
            std::filesystem::create_directories(path.parent_path());
        }

        if (
            std::filesystem::exists(path) and
            not std::filesystem::is_regular_file(path)
        ){
            std::cout << "Error: The specified path is not a regular file.\n";
            return 1;
        }

        std::ofstream ofile(path, std::ios::out | std::ios::app);

        if (not ofile.is_open()){
            std::cout << "Error: Could not open the file for appending.\n";
            return 1;
        }

        if (argc >= 3){
            ofile << argv[2];
        }

        if (not ofile.good()){
            std::cout << "Error: Failed while appending to the file.\n";
            return 1;
        }

        ofile.close();

        std::cout << "Successfully "
                  << (argc >= 3 ? "appended to " : "created/verified ")
                  << path << '\n';
    }
    catch (const std::filesystem::filesystem_error& err){
        std::cout << "Encountered a " << err.what()
                  << "\nCould not append to the file.\n";
        return 1;
    }

    return 0;
}