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

    active m;

    auto cli1 = (
        (
            option("a").set(m.a),
            option("b").set(m.b),
            option("c").set(m.c)
        ).doc("group abc")
        & (
            option("d").set(m.d),
            option("e").set(m.e),
            option("f").set(m.f)
        ).doc("group def")
    );

    run_wrapped_variants(args, cli1,
              [&]{ m = active{}; },
              [&]{ CHECK(m == matches); });


    auto cli2 = (
        (
            option("x"),
            (
                option("a").set(m.a),
                option("b").set(m.b),
                option("c").set(m.c)
            ).doc("group abc")
        ).doc("group x(abc)")
        & (
            option("d").set(m.d),
            option("e").set(m.e),
            option("f").set(m.f)
        ).doc("group def")
    );

    run_wrapped_variants(args, cli2,
              [&]{ m = active{}; },
              [&]{ CHECK(m == matches); });


    auto cli3 = (
        (
            (   option("a").set(m.a),
                option("b").set(m.b)
            ).doc("group ab")
            ,
            option("c").set(m.c)
        ).doc("group (ab)c")
        & (
            (   option("d").set(m.d),
                option("e").set(m.e)
            ).doc("group de")
            ,
            option("f").set(m.f)
        ).doc("group (de)f")
    );

    run_wrapped_variants(args, cli3,
              [&]{ m = active{}; },
              [&]{ CHECK(m == matches); });


    auto cli4 = (
        (
            (
                (   option("a").set(m.a),
                    option("b").set(m.b)
                ).doc("group ab")
                ,
                option("c").set(m.c)
            ).doc("group (ab)c"),
            option("x")
        ).doc("group ((ab)c)x")
        & (
            (
                (   option("d").set(m.d),
                    option("e").set(m.e)
                ).doc("group de")
                ,
                option("f").set(m.f)
            ).doc("group (de)f"),
            option("y")
        ).doc("group ((de)f)y")
    );

    run_wrapped_variants(args, cli4,
              [&]{ m = active{}; },
              [&]{ CHECK(m == matches); });

}

} // namespace


//-------------------------------------------------------------------
TEST_CASE("sequence of groups", "[blocking]")
{
    test({""}, active{});

    test({"a"}, active{1,0,0,0,0,0});
    test({"b"}, active{0,1,0,0,0,0});
    test({"c"}, active{0,0,1,0,0,0});

    test({"d"}, active{0,0,0,0,0,0});
    test({"e"}, active{0,0,0,0,0,0});
    test({"f"}, active{0,0,0,0,0,0});

    test({"a", "d"}, active{1,0,0,1,0,0});
    test({"a", "e"}, active{1,0,0,0,1,0});
    test({"a", "f"}, active{1,0,0,0,0,1});

    test({"b", "d"}, active{0,1,0,1,0,0});
    test({"b", "e"}, active{0,1,0,0,1,0});
    test({"b", "f"}, active{0,1,0,0,0,1});

    test({"c", "d"}, active{0,0,1,1,0,0});
    test({"c", "e"}, active{0,0,1,0,1,0});
    test({"c", "f"}, active{0,0,1,0,0,1});

    test({"c", "b", "d"}, active{0,1,1,1,0,0});
    test({"b", "a", "e"}, active{1,1,0,0,1,0});
    test({"c", "a", "f"}, active{1,0,1,0,0,1});

    test({"c", "a", "b", "d"}, active{1,1,1,1,0,0});
    test({"b", "c", "a", "e"}, active{1,1,1,0,1,0});
    test({"c", "b", "a", "f"}, active{1,1,1,0,0,1});

    test({"c", "a", "b", "d", "e"}, active{1,1,1,1,1,0});
    test({"b", "c", "a", "e", "d"}, active{1,1,1,1,1,0});
    test({"c", "b", "a", "f", "d"}, active{1,1,1,1,0,1});
    test({"c", "b", "a", "d", "f"}, active{1,1,1,1,0,1});
    test({"c", "b", "a", "f", "e"}, active{1,1,1,0,1,1});
    test({"c", "b", "a", "e", "f"}, active{1,1,1,0,1,1});

    test({"a", "b", "c", "d", "e", "f"}, active{1,1,1,1,1,1});
    test({"c", "b", "a", "f", "e", "d"}, active{1,1,1,1,1,1});
    test({"c", "b", "a", "f", "d", "e"}, active{1,1,1,1,1,1});
    test({"c", "b", "a", "e", "d", "f"}, active{1,1,1,1,1,1});
}
