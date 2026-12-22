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
    active(bool a_, bool b_, bool c_, bool d_):
        a{a_}, b{b_}, c{c_}, d{d_}
    {}
    bool a = false, b = false, c = false, d = false;
    bool conflict = false;
    std::size_t missing  = 0;

    friend bool operator == (const active& x, const active& y) noexcept {
        return (x.a == y.a && x.b == y.b && x.c == y.c && x.d == y.d &&
                x.conflict == y.conflict && x.missing == y.missing);
    }

    friend std::ostream& operator << (std::ostream& os, const active& x) {
        return print_members(os, x.a, x.b, x.c, x.d, x.conflict, x.missing);
    }
};


//-------------------------------------------------------------------
void test(std::initializer_list<const char*> args,
          const active& matches)
{
    using namespace clipp;

    INFO("arguments: " << to_string(args));

    {
        active m;

        auto cli = required("-a").set(m.a) |
                   required("-b").set(m.b) |
                   required("-c").set(m.c) |
                   required("-d").set(m.d);

        auto res = parse(args, cli);
        m.missing = res.missing().size();
        m.conflict = res.any_conflict();

        CHECK(m == matches);
    }
    {
        active m;

        auto cli = (
            option("?????"),
            (
               required("-a").set(m.a) |
               required("-b").set(m.b) |
               required("-c").set(m.c) |
               required("-d").set(m.d)
            )
        );

        auto res = parse(args, cli);
        m.missing = res.missing().size();
        m.conflict = res.any_conflict();

        CHECK(m == matches);
    }
}

} // namespace


//-------------------------------------------------------------------
TEST_CASE("alternative required flags", "[alternatives][error]")
{
    SECTION("all alternatives missing") {
        active e;
        e.missing = 4;
        test({""}, e);
        test({"x"}, e);
        test({"-x"}, e);
        test({"x", "-y"}, e);
    }

    SECTION("one alternative given") {
        test({"-a"}, active{1,0,0,0});
        test({"-b"}, active{0,1,0,0});
        test({"-c"}, active{0,0,1,0});
        test({"-d"}, active{0,0,0,1});
    }

    SECTION("conflicts") {
        active e;
        e.conflict = true;
        test({"-a","-b"}, e);
        test({"-b","-a"}, e);
        test({"-b","-c"}, e);
        test({"-c","-b"}, e);
        test({"-a","-d"}, e);
        test({"-d","-a"}, e);
        test({"-d","-a","-c"}, e);
        test({"-c","-b","-a"}, e);
        test({"-a","-b","-c", "-d"}, e);
        test({"-c","-a","-d", "-b"}, e);
    }
}
