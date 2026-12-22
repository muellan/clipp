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

#include <type_traits>
#include <utility>

using namespace clipp;

namespace {

using strings = std::vector<std::string>;

struct outcome {
    bool ok;
    strings vals;
    std::string next;
};

bool operator == (const outcome& a, const outcome& b) {
    return a.ok == b.ok && a.vals == b.vals && a.next == b.next;
}
std::ostream& operator << (std::ostream& os, const outcome& x) {
    return print_members(os, x.ok, x.vals, x.next);
}

//{2,5} must not be accepted by factories for single values
#define REJECTS_RANGE(NAME)                                                   \
    template<class T>                                                         \
    auto NAME##_accepts_range(int) ->                                         \
        decltype(NAME({2,5}, "x", std::declval<T&>()), std::true_type{});     \
    template<class T>                                                         \
    std::false_type NAME##_accepts_range(long);                               \
    static_assert(!decltype(NAME##_accepts_range<int>(0))::value, "");

REJECTS_RANGE(value)
REJECTS_RANGE(opt_value)
REJECTS_RANGE(word)
REJECTS_RANGE(opt_word)
REJECTS_RANGE(number)
REJECTS_RANGE(opt_number)
REJECTS_RANGE(integer)
REJECTS_RANGE(opt_integer)
#undef REJECTS_RANGE

} // namespace


//-------------------------------------------------------------------
TEST_CASE("fixed number of values", "[repeat][values]")
{
    strings vals;
    std::string next;

    const auto run = [&](const group& cli, const arg_list& args) {
        vals.clear();
        next.clear();
        const bool ok = !parse(args, cli).any_error();
        return outcome{ok, vals, next};
    };

    SECTION("exactly 3") {
        const auto cli = group{values(3, "name", vals)};
        CHECK(run(cli, {}) == outcome{false, {}, ""});
        CHECK(run(cli, {"a"}) == outcome{false, {"a"}, ""});
        CHECK(run(cli, {"a","b"}) == outcome{false, {"a","b"}, ""});
        CHECK(run(cli, {"a","b","c"}) == outcome{true, {"a","b","c"}, ""});
        CHECK(run(cli, {"a","b","c","d"}) == outcome{false, {"a","b","c"}, ""});
    }

    SECTION("exactly 1 is the same as value") {
        const auto cli = group{values(1, "name", vals)};
        CHECK(run(cli, {"a"}) == outcome{true, {"a"}, ""});
        CHECK(run(cli, {"a","b"}) == outcome{false, {"a"}, ""});
    }

    SECTION("0 = no values allowed") {
        const auto cli = ( values(0, "name", vals), option("-a") );
        CHECK(run(cli, {"-a"}) == outcome{true, {}, ""});
        CHECK(run(cli, {}) == outcome{true, {}, ""});
        CHECK(run(cli, {"x"}) == outcome{false, {}, ""});
        CHECK(usage_lines(cli, "exe").str() == "        exe [-a]");
    }

    SECTION("2 to 4") {
        const auto cli = group{values({2,4}, "name", vals)};
        CHECK(run(cli, {"a"}) == outcome{false, {"a"}, ""});
        CHECK(run(cli, {"a","b"}) == outcome{true, {"a","b"}, ""});
        CHECK(run(cli, {"a","b","c"}) == outcome{true, {"a","b","c"}, ""});
        CHECK(run(cli, {"a","b","c","d"}) == outcome{true, {"a","b","c","d"}, ""});
        CHECK(run(cli, {"a","b","c","d","e"}) == outcome{false, {"a","b","c","d"}, ""});
    }

    SECTION("0 to 2 = optional") {
        const auto cli = group{values({0,2}, "name", vals)};
        CHECK(run(cli, {}) == outcome{true, {}, ""});
        CHECK(run(cli, {"a"}) == outcome{true, {"a"}, ""});
        CHECK(run(cli, {"a","b"}) == outcome{true, {"a","b"}, ""});
        CHECK(run(cli, {"a","b","c"}) == outcome{false, {"a","b"}, ""});
    }

    SECTION("optional values: none or the right number") {
        auto cli = group{opt_values(2, "name", vals)};
        CHECK(run(cli, {}) == outcome{true, {}, ""});
        CHECK(run(cli, {"a"}) == outcome{false, {"a"}, ""});
        CHECK(run(cli, {"a","b"}) == outcome{true, {"a","b"}, ""});
        CHECK(run(cli, {"a","b","c"}) == outcome{false, {"a","b"}, ""});

        cli = group{opt_values({2,3}, "name", vals)};
        CHECK(run(cli, {}) == outcome{true, {}, ""});
        CHECK(run(cli, {"a"}) == outcome{false, {"a"}, ""});
        CHECK(run(cli, {"a","b","c"}) == outcome{true, {"a","b","c"}, ""});
        CHECK(run(cli, {"a","b","c","d"}) == outcome{false, {"a","b","c"}, ""});
    }

    SECTION("additional values go to the next parameter") {
        auto cli = ( values(2, "name", vals), value("next", next) );
        CHECK(run(cli, {"a","b","c"}) == outcome{true, {"a","b"}, "c"});
        CHECK(run(cli, {"a","b"}) == outcome{false, {"a","b"}, ""});
        CHECK(run(cli, {"a","b","c","d"}) == outcome{false, {"a","b"}, "c"});

        cli = ( values({1,3}, "name", vals), value("next", next) );
        CHECK(run(cli, {"a","b"}) == outcome{true, {"a"}, "b"});
        CHECK(run(cli, {"a","b","c"}) == outcome{true, {"a","b"}, "c"});
        CHECK(run(cli, {"a","b","c","d"}) == outcome{true, {"a","b","c"}, "d"});
        CHECK(run(cli, {"a","b","c","d","e"}).ok == false);
    }

    SECTION("option with values") {
        const auto cli = ( option("-p") & values(2, "name", vals),
                           option("-q"), opt_value("next", next) );
        CHECK(run(cli, {"-p","a","b"}) == outcome{true, {"a","b"}, ""});
        CHECK(run(cli, {"-p","a","b","c"}) == outcome{true, {"a","b"}, "c"});
        CHECK(run(cli, {"-p","a","b","-q","c"}) == outcome{true, {"a","b"}, "c"});
        CHECK(run(cli, {"-q","-p","a","b"}) == outcome{true, {"a","b"}, ""});
        CHECK_FALSE(run(cli, {"-p","a"}).ok);
        CHECK_FALSE(run(cli, {"-p","a","-q","b"}).ok);
        CHECK_FALSE(run(cli, {"-p"}).ok);
        CHECK(run(cli, {"c"}) == outcome{true, {}, "c"});
    }

    SECTION("count applies to each cycle of a repeatable group") {
        const auto cli = repeatable( option("-p") & values(2, "name", vals) );
        CHECK(run(cli, {"-p","a","b"}) == outcome{true, {"a","b"}, ""});
        CHECK(run(cli, {"-p","a","b","-p","c","d"}) == outcome{true, {"a","b","c","d"}, ""});
        CHECK_FALSE(run(cli, {"-p","a","b","-p","c"}).ok);
        CHECK_FALSE(run(cli, {"-p","a","-p","b","c"}).ok);
        CHECK_FALSE(run(cli, {"-p","a","b","c"}).ok);
    }

    SECTION("multiples of 2") {
        const auto cli = group{values(2, "name", vals)}.repeatable(true);
        CHECK(run(cli, {"a","b"}).ok);
        CHECK_FALSE(run(cli, {"a","b","c"}).ok);
        CHECK(run(cli, {"a","b","c","d"}) == outcome{true, {"a","b","c","d"}, ""});
    }

    SECTION("in alternatives") {
        const auto cli = ( ( command("two"), values(2, "name", vals) ) |
                           ( command("some"), values({1,3}, "name", vals) ) );
        CHECK(run(cli, {"two","a","b"}).ok);
        CHECK_FALSE(run(cli, {"two","a"}).ok);
        CHECK(run(cli, {"some","a"}).ok);
        CHECK(run(cli, {"some","a","b","c"}).ok);
        CHECK_FALSE(run(cli, {"some","a","b","c","d"}).ok);
    }

    SECTION("with filter") {
        const auto cli = ( values(2, match::prefix_not("-"), "name", vals),
                           values({1,2}, match::length(3), "abc") );
        CHECK(run(cli, {"a","b","xyz"}) == outcome{true, {"a","b"}, ""});
        CHECK(run(cli, {"a","b","xyz","xyz"}) == outcome{true, {"a","b"}, ""});
        CHECK_FALSE(run(cli, {"a","-b","xyz"}).ok);
        CHECK_FALSE(run(cli, {"a","b","xy"}).ok);
    }
}



//-------------------------------------------------------------------
TEST_CASE("all value factories accept counts", "[repeat][values]")
{
    const int n = 3;
    strings s;
    std::vector<double> d;
    std::vector<int> i;

    struct item { parameter p; bool required; int min; int max; };
    const std::vector<item> items {
        {values(n, "x", s), true, 3, 3},       {values({2,5}, "x", s), true, 2, 5},
        {opt_values(n, "x", s), false, 3, 3},  {opt_values({2,5}, "x", s), false, 2, 5},
        {words(n, "x", s), true, 3, 3},        {words({2,5}, "x", s), true, 2, 5},
        {opt_words(n, "x", s), false, 3, 3},   {opt_words({2,5}, "x", s), false, 2, 5},
        {numbers(n, "x", d), true, 3, 3},      {numbers({2,5}, "x", d), true, 2, 5},
        {opt_numbers(n, "x", d), false, 3, 3}, {opt_numbers({2,5}, "x", d), false, 2, 5},
        {integers(n, "x", i), true, 3, 3},     {integers({2,5}, "x", i), true, 2, 5},
        {opt_integers(n, "x", i), false, 3, 3},{opt_integers({2,5}, "x", i), false, 2, 5}
    };

    for(const auto& x : items) {
        CHECK(x.p.label() == "x");
        CHECK(x.p.required() == x.required);
        CHECK(x.p.blocking());
        CHECK(x.p.repeatable());
        CHECK(x.p.repeat_min() == x.min);
        CHECK(x.p.repeat_max() == x.max);
        CHECK_FALSE(x.p.repeat_unlimited());
    }

    CHECK(bool(parse({"1","2","3"}, group{integers({2,5}, "x", i)})));
    CHECK(i == std::vector<int>{1,2,3});

    //label can be any type of string
    const std::string lbl = "x";
    const char* clbl = "x";
    CHECK(values(n, lbl, s).label() == "x");
    CHECK(values({2,5}, clbl, s).label() == "x");
    CHECK(values({2,5}, "x").label() == "x");
    CHECK(values({n,n+1}, lbl).repeat_max() == 4);
    CHECK(values(s.size() + 2, lbl).repeat_max() == 2);
    //empty label, no limit
    CHECK(values({}, s).label().empty());
    CHECK(values({}, s).repeat_unlimited());
}



//-------------------------------------------------------------------
TEST_CASE("parameter repeat count", "[repeat]")
{
    SECTION("default values") {
        CHECK(value("x").repeat_min() == 1);
        CHECK(value("x").repeat_max() == 1);
        CHECK(values("x").repeat_min() == 1);
        CHECK(values("x").repeat_unlimited());
        CHECK(value("x").repeatable(true).repeat_unlimited());
        CHECK(values(3,"x").repeatable(false).repeat_max() == 1);
        CHECK(values(3,"x").repeatable(false).repeat_min() == 1);
        CHECK(value("x").repeat(5,2).repeat_min() == 2);
        CHECK(value("x").repeat(5,2).repeat_max() == 5);
    }

    SECTION("flags") {
        int n = 0;
        const auto cli = ( option("-v").repeat(1,3)([&]{ ++n; }),
                           option("-a") );
        CHECK(bool(parse({"-a"}, cli)));
        CHECK(n == 0);
        CHECK(bool(parse({"-v"}, cli)));
        CHECK(n == 1);
        n = 0;
        CHECK(bool(parse({"-v","-a","-v","-v"}, cli)));
        CHECK(n == 3);
        const auto res = parse({"-v","-v","-v","-v"}, cli);
        CHECK_FALSE(res);
        CHECK(res.any_bad_repeat());
        CHECK((res.end()-1)->bad_repeat());
        CHECK_FALSE((res.end()-2)->bad_repeat());
    }

    SECTION("joinable flags") {
        const auto cli = joinable( option("-v").repeat(1,3), option("-a") );
        CHECK(bool(parse({"-vvv"}, cli)));
        CHECK(bool(parse({"-vav","-v"}, cli)));
        CHECK_FALSE(bool(parse({"-vvvv"}, cli)));
    }

    SECTION("missing values") {
        int missing = 0;
        int after = -1;
        const auto cli = group{ values(3, "x").if_missing([&](int i) {
            ++missing;
            after = i;
        }) };
        const auto res = parse({"a","b"}, cli);
        CHECK(res.missing().size() == 1);
        CHECK(missing == 1);
        CHECK(after == 1);
    }
}



//-------------------------------------------------------------------
TEST_CASE("documentation of repeat counts", "[repeat][usage][documentation]")
{
    const auto usage = [](const group& cli) {
        return usage_lines(cli, doc_formatting{}.first_column(0)).str();
    };
    const auto doc = [](const group& cli) {
        return documentation(cli, doc_formatting{}.first_column(0).doc_column(20)).str();
    };

    CHECK(usage(group{values(3, "x")}) == "<x> <x> <x>");
    CHECK(usage(group{values(1, "x")}) == "<x>");
    CHECK(usage(group{values({2,5}, "x")}) == "<x>{2,5}");
    CHECK(usage(group{values({0,5}, "x")}) == "[<x>{1,5}]");
    CHECK(usage(group{opt_values(2, "x")}) == "[<x> <x>]");
    CHECK(usage(group{opt_values({2,5}, "x")}) == "[<x>{2,5}]");
    CHECK(usage(group{values("x")}) == "<x>...");
    CHECK(usage(group{value("x").repeat(2, std::numeric_limits<int>::max())})
          == "<x>{2,}");
    CHECK(usage(group{option("-v").repeat(1,3)}) == "[-v]{1,3}");
    CHECK(usage(group{option("-v").repeat(2)}) == "[-v -v]");
    CHECK(usage((option("-p") & values(2, "x"), option("-a")))
          == "[-p <x> <x>] [-a]");

    CHECK(doc(group{values({2,5}, "x") % "text"}) == "<x>{2,5}            text");
    CHECK(doc(group{values(2, "x") % "text"}) == "<x> <x>             text");
    CHECK(doc(group{(option("-p","--pos") & values({2,5}, "x")) % "text"})
          == "-p, --pos <x>{2,5}  text");
    CHECK(doc(group{(option("-p","--pos") & values(2, "x")) % "text"})
          == "-p, --pos <x> <x>   text");
    CHECK(doc(group{(option("-p","--pos") & values("x")) % "text"})
          == "-p, --pos <x>...    text");
    CHECK(doc(group{(option("-p","--pos") & opt_values("x")) % "text"})
          == "-p, --pos <x>...    text");
    CHECK(doc(group{repeatable(option("-p") & values("x")) % "text"})
          == "-p <x>...           text");
}
