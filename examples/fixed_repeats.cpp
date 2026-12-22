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
#include <vector>

#include <clipp.h>


int main(int argc, char* argv[])
{
    using namespace clipp;
    using std::cout;

    std::vector<std::string> origins;
    std::vector<double> weights;
    std::vector<int> color;

    auto cli = (
        values(3, "origin", origins)                         % "exactly 3 origins",
        (option("-w", "--weights")
            & numbers({2,5}, "weight", weights))             % "2 to 5 weights",
        (option("-c", "--color") & opt_integers(3, "channel", color))
                                                             % "none or 3 color channels"
    );

    if(parse(argc, argv, cli)) {
        cout << "origins:";
        for(const auto& o : origins) cout << ' ' << o;
        cout << "\nweights:";
        for(auto w : weights) cout << ' ' << w;
        cout << "\ncolor:";
        for(auto c : color) cout << ' ' << c;
        cout << '\n';
    }
    else {
        cout << make_man_page(cli, argv[0]) << '\n';
    }
}
