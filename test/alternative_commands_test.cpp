/*****************************************************************************
 *
 * CLIPP - command line interfaces for modern C++
 *
 * released under MIT license
 *
 * (c) 2017-2026 André Müller; foss@andremueller-online.de
 *
 *****************************************************************************/

#include "testing.h"

namespace {


//-------------------------------------------------------------------
struct active {
    active() = default;
    explicit
    active(bool a_, bool b_, bool c_, bool d_, bool o_,
           bool block = false, bool confl = false)
    :
        a{a_}, b{b_}, c{c_}, d{d_}, o{o_}, blocked{block}, conflict{confl}
    {}
    bool a = false, b = false, c = false, d = false, o = false;
    bool blocked = false;
    bool conflict = false;

    friend bool operator == (const active& x, const active& y) noexcept {
        return (x.a == y.a && x.b == y.b && x.c == y.c && x.d == y.d &&
                x.o == y.o && x.blocked == y.blocked &&
                x.conflict == y.conflict);
    }

    friend std::ostream& operator << (std::ostream& os, const active& x) {
        return print_members(os, x.a, x.b, x.c, x.d, x.o, x.blocked, x.conflict);
    }
};


//-------------------------------------------------------------------
void test(std::initializer_list<const char*> args,
          const active& matches)
{
    using namespace clipp;

    INFO("arguments: " << to_string(args));

    active m;

    auto cmdA = command("a").set(m.a);
    auto cmdB = command("b").set(m.b);
    auto cmdC = command("c").set(m.c);
    auto cmdD = command("d").set(m.d);
    auto cli = (cmdA | cmdB | ( (cmdC | cmdD), option("-o").set(m.o) ));

    auto res = parse(args, cli);
    m.conflict = res.any_conflict();
    m.blocked = res.any_blocked();

    CHECK(m == matches);
}

} // namespace


//-------------------------------------------------------------------
TEST_CASE("alternative commands, some with an option", "[alternatives][commands]")
{
    SECTION("commands") {
        test({"a"}, active{1,0,0,0,0});
        test({"b"}, active{0,1,0,0,0});
        test({"c"}, active{0,0,1,0,0});
        test({"d"}, active{0,0,0,1,0});
    }

    SECTION("option belongs to command") {
        test({"c", "-o"}, active{0,0,1,0,1});
        test({"d", "-o"}, active{0,0,0,1,1});
    }

    SECTION("option doesn't belong to command: blocked, but no conflict") {
        test({"a", "-o"}, active{1,0,0,0,0, 1,0});
        test({"b", "-o"}, active{0,1,0,0,0, 1,0});
    }

    SECTION("conflicting commands: conflict, but not blocked") {
        test({"a", "b"}, active{0,0,0,0,0, 0,1});
        test({"a", "c"}, active{0,0,0,0,0, 0,1});
        test({"a", "d"}, active{0,0,0,0,0, 0,1});

        test({"b", "a"}, active{0,0,0,0,0, 0,1});
        test({"b", "c"}, active{0,0,0,0,0, 0,1});
        test({"b", "d"}, active{0,0,0,0,0, 0,1});

        test({"c", "a"}, active{0,0,0,0,0, 0,1});
        test({"c", "b"}, active{0,0,0,0,0, 0,1});
        test({"c", "d"}, active{0,0,0,0,0, 0,1});

        test({"d", "a"}, active{0,0,0,0,0, 0,1});
        test({"d", "b"}, active{0,0,0,0,0, 0,1});
        test({"d", "c"}, active{0,0,0,0,0, 0,1});
    }
}
