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
        return (x.a == y.a && x.b == y.b && x.c == y.c && x.d == y.d);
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

    auto cli =  (
        joinable(option("a").set(m.a),
                 option("b").set(m.b)),
        joinable(option("-a").set(m.c),
                 option("-b").set(m.d))  );

    parse(args, cli);

    run_wrapped_variants(args, cli,
              [&]{ m = active{}; },
              [&]{ CHECK(m == matches); });
}

} // namespace


//-------------------------------------------------------------------
TEST_CASE("two groups of joinable flags with different prefixes", "[joinable]")
{
    SECTION("first group") {
        test({""}, active{});

        test({"a"},     active{1,0,0,0});
        test({"b"},     active{0,1,0,0});
        test({"a","b"}, active{1,1,0,0});
        test({"b","a"}, active{1,1,0,0});
        test({"ab"},    active{1,1,0,0});
        test({"ba"},    active{1,1,0,0});
    }

    SECTION("second group") {
        test({"-a"},      active{0,0,1,0});
        test({"-b"},      active{0,0,0,1});
        test({"-a","-b"}, active{0,0,1,1});
        test({"-b","-a"}, active{0,0,1,1});
        test({"-ab"},     active{0,0,1,1});
        test({"-ba"},     active{0,0,1,1});
        test({"-b-a"},    active{0,0,1,1});
        test({"-a-b"},    active{0,0,1,1});
    }

    SECTION("invalid arguments") {
        test({"--ab"}, active{});
        test({"ab-"},  active{});
        test({"ba-"},  active{});
        test({"a-b"},  active{});
        test({"b-a"},  active{});
    }
}
