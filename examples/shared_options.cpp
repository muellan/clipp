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

    std::string file, out;
    bool verbose = false, force = false;

    //options that are used by more than one command
    auto common = (
        (option("-o", "--out") & value("outfile", out)) % "output file",
        option("-v", "--verbose").set(verbose)          % "show detailed output"
    );

    auto cli = (
        ( command("pack"),   value("file", file) % "input file", common,
          option("-f", "--force").set(force) % "overwrite existing files" ) |
        ( command("unpack"), value("file", file) % "input file", common )
    );

    if(parse(argc, argv, cli)) {
        cout << "file: " << file << "\nout: " << out
             << "\nverbose: " << verbose << "\nforce: " << force << '\n';
    }
    else {
        auto fmt = doc_formatting{}
            .hide_optional_in_usage(true)   //only show what is required
            .hide_duplicates_in_doc(true);  //describe shared options only once

        cout << make_man_page(cli, "archive", fmt) << '\n';
    }
}
