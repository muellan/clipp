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

enum class mode { none, one, two };

struct from_string {
    from_string() = default;
    explicit from_string(const char* s): text(s) {}
    std::string text;
};

int calls = 0;
void count_call() { ++calls; }
void count_length(const char* s) { calls += int(std::strlen(s)); }

} // namespace


//-------------------------------------------------------------------
TEST_CASE("setting values", "[actions]")
{
    using namespace clipp;

    SECTION("constants") {
        mode m = mode::none;
        int n = 0;
        double x = 0;
        std::string s;
        bool b = true;
        auto cli = group{option("-a").set(m, mode::two).set(n, 5).set(b, false)
                                     .set(x, 3).set(s, "text")};
        CHECK(bool(parse({"-a"}, cli)));
        CHECK(m == mode::two);
        CHECK(n == 5);
        CHECK_FALSE(b);
        CHECK(x == 3.0);
        CHECK(s == "text");
    }
    SECTION("converted arguments") {
        int n = 0;
        std::string s;
        std::vector<int> v;
        bool b = false;
        from_string f;
        auto cli = group{value("x", n, s, v, b, f)};
        CHECK(bool(parse({"42"}, cli)));
        CHECK(n == 42);
        CHECK(s == "42");
        CHECK(v == (std::vector<int>{42}));
        CHECK(b);
        CHECK(f.text == "42");
    }
    SECTION("targets keep their values, if there is no argument") {
        int n = 7;
        std::string s = "default";
        auto cli = (opt_value("n", n), option("-s") & value("s", s));
        CHECK(bool(parse({}, cli)));
        CHECK((n == 7 && s == "default"));
    }
}


//-------------------------------------------------------------------
TEST_CASE("calling functions", "[actions]")
{
    using namespace clipp;

    calls = 0;
    int captured = 0;

    CHECK(bool(parse({"-a"}, group{option("-a").call(count_call)})));
    CHECK(calls == 1);

    CHECK(bool(parse({"-a"}, group{option("-a")(count_call)})));
    CHECK(calls == 2);

    CHECK(bool(parse({"abc"}, group{value("x", count_length)})));
    CHECK(calls == 5);

    CHECK(bool(parse({"abc"}, group{value("x").call([&](const char*) { ++captured; })
                                              .call([&] { ++captured; })})));
    CHECK(captured == 2);
}


//-------------------------------------------------------------------
TEST_CASE("target operators", "[actions]")
{
    using namespace clipp;
    bool a = false, b = false;
    int n = 0, m = 0;

    auto cli = (
        option("-a") >> a,
        b << option("-b"),
        option("-n") & integer("n") >> n >> [&](const char* s) { m = 2 * std::atoi(s); }
    );
    CHECK(bool(parse({"-a", "-b", "-n", "4"}, cli)));
    CHECK((a && b));
    CHECK(n == 4);
    CHECK(m == 8);
}


//-------------------------------------------------------------------
TEST_CASE("action function objects", "[actions]")
{
    using namespace clipp;
    int n = 0;
    bool b = false;

    auto cli = (
        option("-i").repeatable(true).call(increment(n)),
        option("-d").repeatable(true).call(decrement(n)),
        option("-t").repeatable(true).call(increment(n, 10)),
        option("-f").repeatable(true).call(flip(b)),
        option("-s").call(set(b)),
        option("-u").call(unset(b))
    );

    parse({"-i", "-i", "-d", "-t", "-t"}, cli);
    CHECK(n == 21);
    parse({"-f"}, cli);
    CHECK(b);
    parse({"-u"}, cli);
    CHECK_FALSE(b);
    parse({"-s"}, cli);
    CHECK(b);
    parse({"-f", "-f", "-f"}, cli);
    CHECK_FALSE(b);
}
