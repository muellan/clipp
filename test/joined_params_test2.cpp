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
struct counters {
    counters() = default;

    explicit
    counters(int a_, int b_): a{a_}, b{b_} {}

    int a = 0, b = 0;

    friend bool operator == (const counters& x, const counters& y) noexcept {
        return (x.a == y.a && x.b == y.b);
    }

    friend std::ostream& operator << (std::ostream& os, const counters& x) {
        return print_members(os, x.a, x.b);
    }
};


//-------------------------------------------------------------------
void test(std::initializer_list<const char*> args,
          const counters& matches)
{
    using namespace clipp;

    counters m;
    auto cli1 = joinable(
        repeatable(
            option("a").call([&]{++m.a;}),
            option("b").call([&]{++m.b;})
        )
    );

    run_wrapped_variants(args, cli1,
              [&]{ m = counters{}; },
              [&]{ CHECK(m == matches); });


    auto cli2 = joinable(
        repeatable( option("a").call([&]{++m.a;}) ),
        repeatable( option("b").call([&]{++m.b;}) )
    );

    run_wrapped_variants(args, cli2,
              [&]{ m = counters{}; },
              [&]{ CHECK(m == matches); });
}

} // namespace


//-------------------------------------------------------------------
TEST_CASE("joinable and repeatable flags", "[joinable][repeatable]")
{
    test({}, counters{});

    test({"a"}, counters{1,0});
    test({"b"}, counters{0,1});

    test({"a","a"}, counters{2,0});
    test({"b","b"}, counters{0,2});
    test({"a","b"}, counters{1,1});

    test({"a","a","a"}, counters{3,0});
    test({"b","b","b"}, counters{0,3});
    test({"a","b","a"}, counters{2,1});
    test({"b","a","b"}, counters{1,2});

    test({"b","a","a","b"}, counters{2,2});
    test({"a","b","b","a"}, counters{2,2});

    test({"aa"}, counters{2,0});
    test({"bb"}, counters{0,2});

    test({"aaa"}, counters{3,0});
    test({"bbb"}, counters{0,3});

    test({"abbb"}, counters{1,3});
    test({"abba"}, counters{2,2});
    test({"baba"}, counters{2,2});
    test({"abab"}, counters{2,2});

    test({"abaabbabbbbaaabaabababab"}, counters{12,12});

    test({"a", "bba", "b", "aba", "bb", "aaaa"}, counters{8,6});
}
