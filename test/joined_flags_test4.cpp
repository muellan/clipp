/*****************************************************************************
 *
 * CLIPP - command line interfaces for modern C++
 *
 * released under MIT license
 *
 * (c) 2017-2018 André Müller; foss@andremueller-online.de
 *
 *****************************************************************************/

#include "testing.h"

namespace {


//-------------------------------------------------------------------
struct active {
    active() = default;
    active(bool a_, bool b_, bool c_, bool d_):
        a{a_}, b{b_}, c{c_}, d{d_}
    {}
    bool a = false, b = false, c = false, d = false;

    friend bool operator == (const active& x, const active& y) noexcept {
        return x.a == y.a && x.b == y.b && x.c == y.c && x.d == y.d;
    }

    friend std::ostream& operator << (std::ostream& os, const active& x) {
        return print_members(os, x.a, x.b, x.c, x.d);
    }
};


//-------------------------------------------------------------------
void test(std::initializer_list<const char*> args,
          const active& matches)
{
    using namespace clipp;
    active m;

    auto cli = joinable(
        option("-a").set(m.a),
        option("-b").set(m.b),
        option("-c").set(m.c),
        option("-d").set(m.d));

    run_wrapped_variants(args, cli,
              [&]{ m = active{}; },
              [&]{ CHECK(m == matches); });
}

} // namespace


//-------------------------------------------------------------------
TEST_CASE("four joinable flags with common prefix", "[joinable]")
{
    SECTION("valid arguments") {
        test({""}, active{});

        test({"-a"},           active{1,0,0,0});
        test({"-b"},           active{0,1,0,0});
        test({"-c"},           active{0,0,1,0});
        test({"-d"},           active{0,0,0,1});
        test({"-a","-b"},      active{1,1,0,0});
        test({"-c","-b"},      active{0,1,1,0});
        test({"-d","-a","-c"}, active{1,0,1,1});
        test({"-ab"},          active{1,1,0,0});
        test({"-ac"},          active{1,0,1,0});
        test({"-ad"},          active{1,0,0,1});
        test({"-abd"},         active{1,1,0,1});
        test({"-cab"},         active{1,1,1,0});
        test({"-abcd"},        active{1,1,1,1});
        test({"-cadb"},        active{1,1,1,1});
    }

    SECTION("invalid arguments") {
        test({"cxadb"},  active{});
        test({"-cxadb"}, active{});
        test({"--abc"},  active{});
        test({"--bca"},  active{});
        test({"-cab-"},  active{});
        test({"-c-ad-"}, active{});
    }
}
