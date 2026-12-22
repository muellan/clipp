/*****************************************************************************
 *
 * demo program - part of CLIPP (command line interfaces for modern C++)
 *
 * released under MIT license
 *
 * (c) 2017-2019 André Müller; foss@andremueller-online.de
 *
 *****************************************************************************/

#include <iostream>
#include <string>
#include <vector>

#include <clipp.h>


int main(int argc, char* argv[])
{
    using namespace clipp;
    using std::cout;

    std::vector<std::string> others;

    bool ignoreUnknown = false;

    auto cli = (
        option("-a") % "option a",
        option("-b") % "option b",
        option("-c") % "option c",
        option("--undefdok").set(ignoreUnknown) % "ignore unsopported args",
        any_other(others)
    );

    auto result = parse(argc, argv, cli);
    const bool unknownOK = ignoreUnknown || others.empty();

    if(result && unknownOK) {
        cout << "OK\n";

        if (!others.empty()) {
            cout << "The following args are not supported:\n";
            for(const auto& arg : others) {
                cout << "    '" << arg << "'\n";
            }
        }
    }
    else {
        cout << "FATAL ERROR\n";
        for(const auto& arg : others) {
            cout << "    '" << arg << "' is not supported\n";
        }
        cout << "Usage:\n" << make_man_page(cli,argv[0]) << '\n';
    }
}
