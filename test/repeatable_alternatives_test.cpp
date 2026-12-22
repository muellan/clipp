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
    active(bool a_, bool b_,
           std::initializer_list<int> i_, std::initializer_list<int> j_)
    :
        a{a_}, b{b_}, i{i_}, j{j_}
    {}
    bool a = false, b = false;
    std::vector<int> i, j;

    friend bool operator == (const active& x, const active& y) noexcept {
        return x.a == y.a && x.b == y.b &&
               x.i == y.i &&
               x.j == y.j;
    }

    friend std::ostream& operator << (std::ostream& os, const active& x) {
        return print_members(os, x.a, x.b, x.i, x.j);
    }
};


//-------------------------------------------------------------------
void test(std::initializer_list<const char*> args,
          const active& matches)
{
    using namespace clipp;

    active m;

    auto cli = repeatable(
        ( option("a").set(m.a) & value("i",m.i) ) |
        ( option("b").set(m.b) & value("j",m.j) )
    );

    run_wrapped_variants(args, cli,
              [&]{ m = active{}; },
              [&]{ CHECK(m == matches); });
}

} // namespace


//-------------------------------------------------------------------
TEST_CASE("repeatable group of alternatives", "[repeatable][alternatives]")
{
    test({""}, active{});

    test({"a"}, active{1,0, {}, {} });
    test({"b"}, active{0,1, {}, {} });

    test({"a", "12"}, active{1,0, {12}, {} });
    test({"b", "34"}, active{0,1, {}, {34} });

    test({"a", "12", "b", "34"}, active{1,1, {12}, {34} });

    test({"a", "12", "a", "34"}, active{1,0, {12,34}, {} });

    test({"b", "12", "b", "34"}, active{0,1, {}, {12,34} });

    test({"a", "1", "b", "2", "a", "3"}, active{1,1, {1,3}, {2} });

    test({"a", "1", "b", "2", "b", "4", "a", "3"}, active{1,1, {1,3}, {2,4} });

    test({"a", "b", "2", "b", "a", "3"}, active{1,1, {3}, {2} });
}
