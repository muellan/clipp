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
    active(bool a_, bool b_): a{a_}, b{b_} {}
    bool a = false, b = false;

    friend bool operator == (const active& x, const active& y) noexcept {
        return (x.a == y.a && x.b == y.b);
    }

    friend std::ostream& operator << (std::ostream& os, const active& x) {
        return print_members(os, x.a, x.b);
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
            option("-b").set(m.b) );

    run_wrapped_variants(args, cli,
              [&]{ m = active{}; },
              [&]{ CHECK(m == matches); });
}

} // namespace


//-------------------------------------------------------------------
TEST_CASE("joinable flags with common prefix", "[joinable]")
{
    SECTION("valid arguments") {
        test({""}, active{});

        test({"-a"},      active{1,0});
        test({"-b"},      active{0,1});
        test({"-a","-b"}, active{1,1});
        test({"-b","-a"}, active{1,1});
        test({"-ab"},     active{1,1});
        test({"-ba"},     active{1,1});
        test({"-a-b"},    active{1,1});
        test({"-b-a"},    active{1,1});
    }

    SECTION("invalid arguments") {
        test({"--ab"}, active{});
        test({"--ab"}, active{});
        test({"bca"},  active{});
        test({"bca-"}, active{});
        test({"bc-a"}, active{});
    }
}
