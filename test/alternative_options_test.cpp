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

    friend bool operator == (const active& x, const active& y) noexcept {
        return (x.a == y.a && x.b == y.b && x.c == y.c &&
                x.d == y.d && x.conflict == y.conflict);
    }

    friend std::ostream& operator << (std::ostream& os, const active& x) {
        return print_members(os, x.a, x.b, x.c, x.d, x.conflict);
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

        auto cli = option("-a").set(m.a) |
                   option("-b").set(m.b) |
                   option("-c").set(m.c) |
                   option("-d").set(m.d);

        auto res = parse(args, cli);
        m.conflict = res.any_conflict();

        CHECK(m == matches);
    }
    {
        active m;

        auto cli = (
            option("?????"),
            (
                option("-a").set(m.a) |
                option("-b").set(m.b) |
                option("-c").set(m.c) |
                option("-d").set(m.d)
            )
        );

        auto res = parse(args, cli);
        m.conflict = res.any_conflict();

        CHECK(m == matches);
    }
}

} // namespace


//-------------------------------------------------------------------
TEST_CASE("alternative options are mutually exclusive", "[alternatives]")
{
    SECTION("no conflict") {
        test({""}, active{});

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
        test({"-c","-b"}, e);
        test({"-d","-c"}, e);
        test({"-a","-d"}, e);

        test({"-a","-b","-c"}, e);
        test({"-c","-b","-a"}, e);
        test({"-d","-a","-c"}, e);

        test({"-a","-b","-c", "-d"}, e);
        test({"-d","-c","-b", "-a"}, e);
        test({"-c","-b","-a", "-d"}, e);
        test({"-d","-a","-c", "-b"}, e);
    }
}
