/*****************************************************************************
 *
 * demo program - part of CLIPP (command line interfaces for modern C++)
 *
 * released under MIT license
 *
 * (c) 2017-2026 André Müller; foss@andremueller-online.de
 *
 *****************************************************************************/

#include <iostream>
#include <string>

#include <clipp.h>


int main(int argc, char* argv[])
{
    using namespace clipp;
    using std::cout;

    bool recursive = false;
    std::string ext;

    auto cli = (
        //matches "-r", "-R", "--recursive", "--Recursive", "--RECURSIVE", ...
        option("-r", "--recursive").nocase(true).set(recursive) % "search in subfolders",
        //matches only "-ext"
        (option("-ext") & value("extension", ext))              % "file extension"
    );

    if(parse(argc, argv, cli)) {
        cout << "recursive: " << (recursive ? "yes" : "no") << '\n'
             << "extension: " << ext << '\n';
    }
    else {
        cout << make_man_page(cli, argv[0]) << '\n';
    }
}
