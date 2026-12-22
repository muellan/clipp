/*****************************************************************************
 *
 * CLIPP - command line interfaces for modern C++
 *
 * released under MIT license
 *
 * (c) 2017-2026 André Müller; foss@andremueller-online.de
 *
 *****************************************************************************/

#include "testing.h"

using namespace clipp;


//-------------------------------------------------------------------
TEST_CASE("parse overloads for argc, argv", "[parse]")
{
    std::string arg0 = "exe", arg1 = "-a", arg2 = "x";
    char* argv[] = {&arg0[0], &arg1[0], &arg2[0], nullptr};
    const char* cargv[] = {"exe", "-a", "x", nullptr};
    const char* const ccargv[] = {"exe", "-a", "x", nullptr};

    bool a = false;
    std::string x;
    const auto cli = ( option("-a").set(a), value("x", x) );

    const auto check = [&](const parsing_result& res) {
        CHECK(bool(res));
        CHECK(a);
        CHECK(x == "x");
        REQUIRE(res.begin() != res.end());
        CHECK(res.begin()->index() == 1);
        a = false;
        x.clear();
    };

    check(parse(3, argv, cli));
    check(parse(3, cargv, cli));
    check(parse(3, ccargv, cli));

    char** p = argv;
    const char** cp = cargv;
    check(parse(3, p, cli));
    check(parse(3, cp, cli));

    //custom offset
    CHECK(parse(3, cp, cli, 2).begin()->index() == 2);
    CHECK_FALSE(a);
    CHECK_FALSE(bool(parse(1, cp, cli)));
    CHECK_FALSE(bool(parse(0, cp, cli)));
}
