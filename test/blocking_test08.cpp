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
    active(bool a_, bool b_, bool c_, bool d_, bool e_, bool f_) :
        a{a_}, b{b_}, c{c_}, d{d_}, e{e_}, f{f_}
    {}
    bool a = false, b = false, c = false, d = false, e = false, f = false;

    friend bool operator == (const active& x, const active& y) noexcept {
        return (x.a == y.a && x.b == y.b && x.c == y.c &&
                x.d == y.d && x.e == y.e && x.f == y.f );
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
        option("a").set(m.a),
        option("b").set(m.b) & (
            option("c").set(m.c) & (
                option("d").set(m.d) & option("e").set(m.e)
            )
        ),
        option("f").set(m.f)
    );

    run_wrapped_variants(args, cli,
              [&]{ m = active{}; },
              [&]{ CHECK(m == matches); });
}

} // namespace


//-------------------------------------------------------------------
TEST_CASE("nested sequences", "[blocking]")
{
    test({""}, active{});

    test({"a"}, active{1, 0,0,0,0, 0});
    test({"f"}, active{0, 0,0,0,0, 1});

    test({"b"},                active{0, 1,0,0,0, 0});
    test({"b", "c"},           active{0, 1,1,0,0, 0});
    test({"b", "c", "d"},      active{0, 1,1,1,0, 0});
    test({"b", "c", "d", "e"}, active{0, 1,1,1,1, 0});

    test({"a", "b"},                active{1, 1,0,0,0, 0});
    test({"a", "b", "c"},           active{1, 1,1,0,0, 0});
    test({"a", "b", "c", "d"},      active{1, 1,1,1,0, 0});
    test({"a", "b", "c", "d", "e"}, active{1, 1,1,1,1, 0});

    test({"a", "b", "f"},                active{1, 1,0,0,0, 1});
    test({"a", "b", "c", "f"},           active{1, 1,1,0,0, 1});
    test({"a", "b", "c", "d", "f"},      active{1, 1,1,1,0, 1});
    test({"a", "b", "c", "d", "e", "f"}, active{1, 1,1,1,1, 1});

    test({"f", "b", "a"},                active{1, 1,0,0,0, 1});
    test({"f", "b", "c", "a"},           active{1, 1,1,0,0, 1});
    test({"f", "b", "c", "d", "a"},      active{1, 1,1,1,0, 1});
    test({"f", "b", "c", "d", "e", "a"}, active{1, 1,1,1,1, 1});

    test({"c"},                active{0, 0,0,0,0, 0});
    test({"d"},                active{0, 0,0,0,0, 0});
    test({"e"},                active{0, 0,0,0,0, 0});

    test({"b", "d"},           active{0, 1,0,0,0, 0});
    test({"b", "e"},           active{0, 1,0,0,0, 0});
    test({"b", "c", "e"},      active{0, 1,1,0,0, 0});
}
