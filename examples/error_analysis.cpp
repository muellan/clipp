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

enum class mode {
    none, init, launch
};

int main(int argc, char* argv[])
{
    using namespace clipp;
    using std::cout;

    mode selected = mode::none;
    std::vector<std::string> unrecognized;

    auto cli = (
        (   
            command("init").set(selected,mode::init),
            value("mission")        % "name of the new mission profile",
            option("-f", "--force") % "overwrite existing mission profile"
        ) |
        (
            command("launch").set(selected,mode::launch),
            "countdown in seconds" %
                ( required("-c", "--count-down") & integer("seconds") ),
            "holddown time in seconds (default is 1s)" %
                ( option("-h", "--hold-down") & integer("seconds") ) 
        )
        ,
        any_other(unrecognized)
    );

    auto result = parse(argc, argv, cli);

    bool printDocs = false;
    if(selected == mode::none) {
        printDocs = true;
        cout << "You have to select a mode ('init' or 'launch')!\n";
    }
    else if(!result || !unrecognized.empty()) {
        cout << "Wrong command line arguments!\n";

        for(const auto& m : result.missing()) {
            if(!m.param()->flags().empty()) {
                cout << "Missing option '" << m.param()->flags().front();
            }
            else if(!m.param()->label().empty()) {
                cout << "Missing value '" + m.param()->label();
            }
            cout << "' after index " << m.after_index() << '\n';
        }

        for(const auto& arg : unrecognized) {
            cout << "Argument not recognized: " + arg + '\n';
        }

        printDocs = true;
    }
        
    if(printDocs) {
        auto fmt = doc_formatting{}.first_column(4)
                                   .doc_column(32)
                                   .last_column(100);

        cout << "\nUsage:\n" + usage_lines(cli, argv[0], fmt).str() + '\n'
             << "\nOptions:\n" + documentation(cli,fmt).str() + '\n';
    }


}
