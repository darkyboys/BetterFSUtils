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
        std::cout << "The workspace directory could not be created. Can not perform read :(\n";
        return 1;
    }

    sandbox::sandbox("~/.local/share/openutilsmcp/workspace");

    char usage[] = R"(
`read` is a tool which allows reading a file by giving it's file path. It only takes one argument either -d to show this usage guide or the path to the file you want to read to give it's content. Rest of the arguments are completely ignored.
    )";

    if (argc == 1){
        std::cout << usage;
        return 0;
    }
    if (argc > 2){
        std::cout << "Warning: Ignoring all the arguments after "<<argv[1]<<". This is not harmful. read will still read the file or give the usage description.\n";
    }

    std::string arg = argv[1];

    if (arg == "-d"){
        std::cout << usage;
        return 0;
    }

    if (not (
        std::filesystem::exists(arg) and std::filesystem::is_regular_file(arg)
    )){
        std::cout << "Error: The file is inaccessible or does not exist.\n";
        return 1;
    }

    std::ifstream ifile(arg);
    std::string content , temp;
    while(
        std::getline(
            ifile, temp
        )
    ) content += temp + '\n';

    if (
        content.length() > 0
    ) content.pop_back();

    std::cout << "File's content: "<<content <<"\n\n --- This file ends here ---\n";

    return 0;
}