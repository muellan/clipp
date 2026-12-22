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
          const active& matches,
          const active& missing)
{
    using namespace clipp;

    active v;
    active m;

    auto cli = (
        option("a").set(v.a).if_missing(set(m.a)),
        (
            option("b").set(v.b).if_missing(set(m.b)) |
            required("c").set(v.c).if_missing(set(m.c))
        ),
        (
            required("d").set(v.d).if_missing(set(m.d)) |
            required("e").set(v.e).if_missing(set(m.e))
        ),
        required("f").set(v.f).if_missing(set(m.f))
    );

    run_wrapped_variants(args, cli,
              [&]{ m = active{}; v = active{}; },
              [&]{ CHECK(v == matches); CHECK(m == missing); });

}

} // namespace


//-------------------------------------------------------------------
TEST_CASE("missing parameters in groups of alternatives", "[alternatives][error]")
{
    test({""}, active{0,0,0,0,0,0}, active{0,0,0,1,1,1});

    test({"a"}, active{1,0,0,0,0,0}, active{0,0,0,1,1,1});
    test({"b"}, active{0,1,0,0,0,0}, active{0,0,0,1,1,1});
    test({"c"}, active{0,0,1,0,0,0}, active{0,0,0,1,1,1});
    test({"d"}, active{0,0,0,1,0,0}, active{0,0,0,0,0,1});
    test({"e"}, active{0,0,0,0,1,0}, active{0,0,0,0,0,1});
    test({"f"}, active{0,0,0,0,0,1}, active{0,0,0,1,1,0});

    test({"d", "f"}, active{0,0,0,1,0,1}, active{0,0,0,0,0,0});
    test({"e", "f"}, active{0,0,0,0,1,1}, active{0,0,0,0,0,0});

    test({"b", "f"}, active{0,1,0,0,0,1}, active{0,0,0,1,1,0});
    test({"c", "f"}, active{0,0,1,0,0,1}, active{0,0,0,1,1,0});

    test({"b", "d", "f"}, active{0,1,0,1,0,1}, active{0,0,0,0,0,0});
    test({"c", "d", "f"}, active{0,0,1,1,0,1}, active{0,0,0,0,0,0});

    test({"b", "e", "f"}, active{0,1,0,0,1,1}, active{0,0,0,0,0,0});
    test({"c", "e", "f"}, active{0,0,1,0,1,1}, active{0,0,0,0,0,0});
}
