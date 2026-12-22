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
    active(bool a_, bool b_, bool c_, bool d_, bool e_, bool f_, int i_ = 0) :
        a{a_}, b{b_}, c{c_}, d{d_}, e{e_}, f{f_}, i{i_}
    {}
    bool a = false, b = false, c = false, d = false, e = false, f = false;
    int i = 0;

    friend bool operator == (const active& x, const active& y) noexcept {
        return (x.a == y.a && x.b == y.b && x.c == y.c && x.d == y.d &&
                x.e == y.e && x.f == y.f && x.i == y.i);
    }

    friend std::ostream& operator << (std::ostream& os, const active& x) {
        return print_members(os, x.a, x.b, x.c, x.d, x.e, x.f, x.i);
    }
};


//-------------------------------------------------------------------
void test(std::initializer_list<const char*> args,
          const active& matches)
{
    using namespace clipp;

    active m1;
    auto cli1 = (
        command("a").set(m1.a),
        command("b").set(m1.b),
        command("c").set(m1.c),
        command("d").set(m1.d),
        opt_value("i").set(m1.i),
        option("-e").set(m1.e),
        option("-f").set(m1.f)
    );

    //equivalent interface
    active m2;
    auto cli2 = (
        required("a").set(m2.a) &
        required("b").set(m2.b) &
        required("c").set(m2.c) &
        required("d").set(m2.d) &
        (
            opt_value("i").set(m2.i),
            option("-e").set(m2.e),
            option("-f").set(m2.f)
        )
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
TEST_CASE("sequence of commands followed by non-positional parameters", "[blocking]")
{
    test({""}, active{});

    test({"a"},  active{1,0,0,0,0,0, 0});
    test({"b"},  active{});
    test({"c"},  active{});
    test({"d"},  active{});
    test({"12"}, active{});
    test({"-e"}, active{});
    test({"-f"}, active{});

    test({"a", "b"},  active{1,1,0,0,0,0, 0});
    test({"a", "c"},  active{1,0,0,0,0,0, 0});
    test({"a", "d"},  active{1,0,0,0,0,0, 0});
    test({"a", "12"}, active{1,0,0,0,0,0, 0});
    test({"a", "-e"}, active{1,0,0,0,0,0, 0});
    test({"a", "-f"}, active{1,0,0,0,0,0, 0});

    test({"a", "b", "c"},  active{1,1,1,0,0,0, 0});
    test({"a", "b", "d"},  active{1,1,0,0,0,0, 0});
    test({"a", "b", "12"}, active{1,1,0,0,0,0, 0});
    test({"a", "b", "-e"}, active{1,1,0,0,0,0, 0});
    test({"a", "b", "-f"}, active{1,1,0,0,0,0, 0});

    test({"a", "b", "c", "d"},  active{1,1,1,1,0,0, 0});
    test({"a", "b", "c", "12"}, active{1,1,1,0,0,0, 0});
    test({"a", "b", "c", "-e"}, active{1,1,1,0,0,0, 0});
    test({"a", "b", "c", "-f"}, active{1,1,1,0,0,0, 0});

    test({"a", "b", "c", "d", "-e"},  active{1,1,1,1,1,0, 0});
    test({"a", "b", "c", "d", "-f"},  active{1,1,1,1,0,1, 0});
    test({"a", "b", "c", "d", "12"},  active{1,1,1,1,0,0, 12});
    test({"a", "b", "c", "d", "-3"},  active{1,1,1,1,0,0, -3});

    test({"a", "b", "c", "d", "12", "-e"},  active{1,1,1,1,1,0, 12});
    test({"a", "b", "c", "d", "12", "-f"},  active{1,1,1,1,0,1, 12});

    //optional positional values can be left out,
    //but if they are given, they must be at their position
    test({"a", "b", "c", "d", "-e", "12"},  active{1,1,1,1,1,0, 0});
    test({"a", "b", "c", "d", "-f", "12"},  active{1,1,1,1,0,1, 0});

    test({"a", "b", "c", "d", "-e", "-f"},  active{1,1,1,1,1,1, 0});
    test({"a", "b", "c", "d", "-f", "-e"},  active{1,1,1,1,1,1, 0});

    test({"a", "b", "c", "d", "12", "-e", "-f"},  active{1,1,1,1,1,1, 12});
    test({"a", "b", "c", "d", "-e", "12", "-f"},  active{1,1,1,1,1,1, 0});
    test({"a", "b", "c", "d", "-e", "-f", "12"},  active{1,1,1,1,1,1, 0});

    test({"a", "b", "c", "d", "12", "-f", "-e"},  active{1,1,1,1,1,1, 12});
    test({"a", "b", "c", "d", "-f", "12", "-e"},  active{1,1,1,1,1,1, 0});
    test({"a", "b", "c", "d", "-f", "-e", "12"},  active{1,1,1,1,1,1, 0});
}
