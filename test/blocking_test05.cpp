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

    //[a] ([b] [c] [d] [e]) [f]
    active m1;
    auto cli1 = (
        option("a").set(m1.a),
        in_sequence(
            option("b").set(m1.b),
            option("c").set(m1.c),
            option("d").set(m1.d),
            option("e").set(m1.e)
        ),
        option("f").set(m1.f)
    );

    //equivalent interface
    active m2;
    auto cli2 = (
        option("a").set(m2.a),
        (
            option("b").set(m2.b) &
            option("c").set(m2.c) &
            option("d").set(m2.d) &
            option("e").set(m2.e)
        ),
        option("f").set(m2.f)
    );

    run_wrapped_variants(args, cli1,
              [&]{ m1 = active{}; },
              [&]{ CHECK(m1 == matches); });

    run_wrapped_variants(args, cli2,
              [&]{ m2 = active{}; },
              [&]{ CHECK(m2 == matches); });
}

} // namespace


//-------------------------------------------------------------------
TEST_CASE("sequence of optional parameters between options", "[blocking]")
{
    test({""}, active{});

    test({"a"},  active{1,0,0,0,0,0});
    test({"b"},  active{0,1,0,0,0,0});
    test({"c"},  active{0,0,0,0,0,0});
    test({"d"},  active{0,0,0,0,0,0});
    test({"e"},  active{0,0,0,0,0,0});
    test({"f"},  active{0,0,0,0,0,1});

    test({"a", "b"},  active{1,1,0,0,0,0});
    test({"a", "c"},  active{1,0,0,0,0,0});
    test({"a", "d"},  active{1,0,0,0,0,0});
    test({"a", "e"},  active{1,0,0,0,0,0});

    test({"b", "a"},  active{1,1,0,0,0,0});
    test({"c", "a"},  active{1,0,0,0,0,0});
    test({"d", "a"},  active{1,0,0,0,0,0});
    test({"e", "a"},  active{1,0,0,0,0,0});

    test({"f", "b"},  active{0,1,0,0,0,1});
    test({"f", "c"},  active{0,0,0,0,0,1});
    test({"f", "d"},  active{0,0,0,0,0,1});
    test({"f", "e"},  active{0,0,0,0,0,1});

    test({"b", "f"},  active{0,1,0,0,0,1});
    test({"c", "f"},  active{0,0,0,0,0,1});
    test({"d", "f"},  active{0,0,0,0,0,1});
    test({"e", "f"},  active{0,0,0,0,0,1});

    test({"a", "f", "b"},  active{1,1,0,0,0,1});
    test({"a", "f", "c"},  active{1,0,0,0,0,1});
    test({"a", "f", "d"},  active{1,0,0,0,0,1});
    test({"a", "f", "e"},  active{1,0,0,0,0,1});

    test({"a", "b", "f"},  active{1,1,0,0,0,1});
    test({"a", "c", "f"},  active{1,0,0,0,0,1});
    test({"a", "d", "f"},  active{1,0,0,0,0,1});
    test({"a", "e", "f"},  active{1,0,0,0,0,1});

    test({"f", "a", "b"},  active{1,1,0,0,0,1});
    test({"f", "a", "c"},  active{1,0,0,0,0,1});
    test({"f", "a", "d"},  active{1,0,0,0,0,1});
    test({"f", "a", "e"},  active{1,0,0,0,0,1});

    test({"a", "f", "b"},  active{1,1,0,0,0,1});
    test({"a", "f", "c"},  active{1,0,0,0,0,1});
    test({"a", "f", "d"},  active{1,0,0,0,0,1});
    test({"a", "f", "e"},  active{1,0,0,0,0,1});

    test({"b", "c"},           active{0,1,1,0,0,0});
    test({"b", "c", "d"},      active{0,1,1,1,0,0});
    test({"b", "c", "d", "e"}, active{0,1,1,1,1,0});

    test({"b", "c", "a"},           active{1,1,1,0,0,0});
    test({"b", "c", "d", "a"},      active{1,1,1,1,0,0});
    test({"b", "c", "d", "e", "a"}, active{1,1,1,1,1,0});

    test({"b", "c", "f"},           active{0,1,1,0,0,1});
    test({"b", "c", "d", "f"},      active{0,1,1,1,0,1});
    test({"b", "c", "d", "e", "f"}, active{0,1,1,1,1,1});

    test({"b", "c", "f", "a"},           active{1,1,1,0,0,1});
    test({"b", "c", "d", "f", "a"},      active{1,1,1,1,0,1});
    test({"b", "c", "d", "e", "f", "a"}, active{1,1,1,1,1,1});

    test({"b", "c", "a", "f"},           active{1,1,1,0,0,1});
    test({"b", "c", "d", "a", "f"},      active{1,1,1,1,0,1});
    test({"b", "c", "d", "e", "a", "f"}, active{1,1,1,1,1,1});

    test({"f", "b", "c", "a"},           active{1,1,1,0,0,1});
    test({"f", "b", "c", "d", "a"},      active{1,1,1,1,0,1});
    test({"f", "b", "c", "d", "e", "a"}, active{1,1,1,1,1,1});

    test({"a", "b", "c"},           active{1,1,1,0,0,0});
    test({"a", "b", "c", "d"},      active{1,1,1,1,0,0});
    test({"a", "b", "c", "d", "e"}, active{1,1,1,1,1,0});

    test({"b", "a", "c"},           active{1,1,0,0,0,0});
    test({"b", "a", "c", "d"},      active{1,1,0,0,0,0});
    test({"b", "a", "c", "d", "e"}, active{1,1,0,0,0,0});

    test({"b", "a", "c"},                active{1,1,0,0,0,0});
    test({"b", "c", "a", "d", "f", "e"}, active{1,1,1,0,0,1});

    test({"c", "b"},           active{0,1,0,0,0,0});
    test({"d", "b"},           active{0,1,0,0,0,0});
    test({"e", "b"},           active{0,1,0,0,0,0});
    test({"c", "d", "b"},      active{0,1,0,0,0,0});
    test({"b", "d", "c"},      active{0,1,0,1,0,0});
    test({"b", "c", "e", "d"}, active{0,1,1,0,1,0});
    test({"b", "d", "c", "e"}, active{0,1,0,1,1,0});

    test({"b", "d"}, active{0,1,0,1,0,0});
    test({"b", "e"}, active{0,1,0,0,1,0});

    test({"c", "d"}, active{});
    test({"c", "e"}, active{});
    test({"d", "c"}, active{});
    test({"d", "e"}, active{});
    test({"e", "d"}, active{});
    test({"e", "c"}, active{});
}
