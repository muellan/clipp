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
    explicit
    active(bool a_, bool b_, bool c_, bool d_, bool e_, bool f_):
        a{a_}, b{b_}, c{c_}, d{d_}, e{e_}, f{f_}
    {}
    bool a = false, b = false, c = false, d = false, e = false, f = false;

    friend bool operator == (const active& x, const active& y) noexcept {
        return (x.a == y.a && x.b == y.b && x.c == y.c && x.d == y.d &&
                x.e == y.e && x.f == y.f);
    }

    friend std::ostream& operator << (std::ostream& os, const active& x) {
        return print_members(os, x.a, x.b, x.c, x.d, x.e, x.f);
    }
};


//-------------------------------------------------------------------
void test(std::initializer_list<const char*> args,
          const active& matches)
{
    using namespace clipp;

    active m;
    auto cli = (
        option("-a", "--aaa").set(m.a),
        option("-b", "--bee").set(m.b),
        option("-c", "--cee").set(m.c),
        option("-d", "--dee").set(m.d),
        option("-e", "--eee").set(m.e),
        option("-f", "--eff").set(m.f) );

    run_wrapped_variants(args, cli,
              [&]{ m = active{}; },
              [&]{ CHECK(m == matches); });
}

} // namespace


//-------------------------------------------------------------------
TEST_CASE("options can be given in any order", "[options]")
{
    SECTION("no options") {
        test({""}, active{});
    }

    SECTION("single option, first flag") {
        test({"-a"}, active{1,0,0,0,0,0});
        test({"-b"}, active{0,1,0,0,0,0});
        test({"-c"}, active{0,0,1,0,0,0});
        test({"-d"}, active{0,0,0,1,0,0});
        test({"-e"}, active{0,0,0,0,1,0});
        test({"-f"}, active{0,0,0,0,0,1});
    }

    SECTION("single option, second flag") {
        test({"--aaa"}, active{1,0,0,0,0,0});
        test({"--bee"}, active{0,1,0,0,0,0});
        test({"--cee"}, active{0,0,1,0,0,0});
        test({"--dee"}, active{0,0,0,1,0,0});
        test({"--eee"}, active{0,0,0,0,1,0});
        test({"--eff"}, active{0,0,0,0,0,1});
    }

    SECTION("all options in varying order") {
        test({"-a", "-b", "-c", "-d", "-e", "-f"}, active{1,1,1,1,1,1});
        test({"-c", "-d", "-a", "-f", "-e", "-b"}, active{1,1,1,1,1,1});

        test({"--aaa", "--bee", "--cee", "--dee", "--eee", "--eff"},
             active{1,1,1,1,1,1});

        test({"--eee", "--bee", "--eff", "--dee", "--aaa", "--cee"},
             active{1,1,1,1,1,1});
    }

    SECTION("several options") {
        test({"-b", "--aaa", "-f", "--dee"}, active{1,1,0,1,0,1});
        test({"-f", "-a", "-b", "--dee"}, active{1,1,0,1,0,1});
    }

    SECTION("repeated options are ignored") {
        test({"-b", "-a", "--bee", "--aaa"}, active{1,1,0,0,0,0});
    }
}
