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
#include <optional>
#include <string>

#include <clipp.h>


//note: std::optional requires C++17
int main(int argc, char* argv[])
{
    using namespace clipp;
    using std::cout;

    struct arg_values {
        std::optional<int> pid;
        std::optional<std::string> name;
    } values;

    auto cli = (
        (option("--pid")  & opt_integer("PID", values.pid)) % "process id",
        (option("--name") & value("name", values.name))     % "process name"
    );

    if(parse(argc, argv, cli)) {
        if(values.pid)  cout << "pid:  " << *values.pid << '\n';
        else            cout << "no pid given\n";

        if(values.name) cout << "name: " << *values.name << '\n';
        else            cout << "no name given\n";
    }
    else {
        cout << make_man_page(cli, argv[0]) << '\n';
    }
}
