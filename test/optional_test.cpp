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

using namespace clipp;


#ifdef CLIPP_HAS_STD_OPTIONAL

//-------------------------------------------------------------------
TEST_CASE("std::optional as target", "[target][optional]")
{
    SECTION("option with optional integer") {
        std::optional<int> pid;
        const auto cli = ( option("--pid") & opt_integer("PID", pid) );

        CHECK(bool(parse(arg_list{}, cli)));
        CHECK_FALSE(pid.has_value());

        CHECK(bool(parse({"--pid"}, cli)));
        CHECK_FALSE(pid.has_value());

        CHECK_FALSE(bool(parse({"--pid", "abc"}, cli)));
        CHECK_FALSE(pid.has_value());

        CHECK_FALSE(bool(parse({"12"}, cli)));
        CHECK_FALSE(pid.has_value());

        CHECK(bool(parse({"--pid", "0"}, cli)));
        CHECK(pid == 0);

        CHECK(bool(parse({"--pid", "-12"}, cli)));
        CHECK(pid == -12);
    }

    SECTION("behaves like other targets if another argument is wrong") {
        std::optional<int> pid;
        const auto cli = group{ option("--pid") & integer("PID", pid) };
        CHECK_FALSE(bool(parse({"--pid", "12", "--oops"}, cli)));
        CHECK(pid == 12);
    }

    SECTION("not engaged, if there's nothing to convert") {
        std::optional<int> i;
        std::optional<unsigned> u;
        std::optional<double> d;
        std::optional<char> c;

        parse({"abc"}, group{value("x", i, u, d, c)});
        CHECK_FALSE(i.has_value());
        CHECK_FALSE(u.has_value());
        CHECK_FALSE(d.has_value());
        CHECK_FALSE(c.has_value());

        parse({"-5"}, group{value("x", i, u, d, c)});
        CHECK(i == -5);
        CHECK_FALSE(u.has_value());
        CHECK(d == -5.0);
        CHECK(c == char(-5));

        parse({"7"}, group{value("x", i, u, d, c)});
        CHECK(i == 7);
        CHECK(u == 7u);
        CHECK(d == 7.0);
        CHECK(c == '7');

        //previous value is kept
        parse({"abc"}, group{value("x", i, u, d, c)});
        CHECK(i == 7);
    }

    SECTION("other types") {
        std::optional<std::string> s;
        std::optional<bool> b;
        std::optional<int> n;
        std::optional<std::vector<int>> v;

        const auto cli = ( option("-s") & value("s", s),
                           option("-b").set(b),
                           option("-n").set(n, 5),
                           option("-v") & integers("v", v) );
        CHECK(bool(parse(arg_list{}, cli)));
        CHECK_FALSE(s.has_value());
        CHECK_FALSE(b.has_value());
        CHECK_FALSE(n.has_value());
        CHECK_FALSE(v.has_value());

        CHECK(bool(parse({"-s", "abc", "-b", "-n", "-v", "1", "2"}, cli)));
        CHECK(s == "abc");
        CHECK(b == true);
        CHECK(n == 5);
        REQUIRE(v.has_value());
        CHECK(*v == std::vector<int>{1,2});
    }

    SECTION("mapping operators") {
        std::optional<int> a, b;
        CHECK(bool(parse({"1", "2"}, ( value("a") >> a, b << value("b") ))));
        CHECK(a == 1);
        CHECK(b == 2);
    }
}

#endif
