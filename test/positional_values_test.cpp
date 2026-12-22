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

bool ok(std::initializer_list<const char*> args, const clipp::group& cli) {
    return bool(clipp::parse(args, cli));
}

} // namespace


//-------------------------------------------------------------------
TEST_CASE("nothing can match before a required positional parameter", "[blocking]")
{
    using namespace clipp;
    const auto cli = (option("-a"), value(match::prefix_not("-"), "x"), option("-b"));

    CHECK(ok({"1"}, cli));
    CHECK(ok({"-a", "1"}, cli));
    CHECK(ok({"1", "-b"}, cli));
    CHECK(ok({"-a", "1", "-b"}, cli));

    CHECK_FALSE(ok({"-b"}, cli));
    CHECK_FALSE(ok({"-b", "1"}, cli));
    //parameters before 'x' are not reachable after 'x' matched
    CHECK_FALSE(ok({"1", "-a"}, cli));
}


//-------------------------------------------------------------------
TEST_CASE("optional positional parameters can be left out", "[blocking]")
{
    using namespace clipp;

    const auto check = [](const parameter& x) {
        const auto cli = (option("-a"), x, option("-b"), option("-c"));

        CHECK(ok({}, cli));
        CHECK(ok({"-a"}, cli));
        CHECK(ok({"-b"}, cli));
        CHECK(ok({"-a", "-b"}, cli));
        CHECK(ok({"-c", "-b"}, cli));

        CHECK(ok({"1"}, cli));
        CHECK(ok({"1", "-b"}, cli));
        CHECK(ok({"-a", "1", "-c", "-b"}, cli));

        //if they are given, they must be at their position
        CHECK_FALSE(ok({"-b", "1"}, cli));
        CHECK_FALSE(ok({"-a", "-b", "1"}, cli));
        CHECK_FALSE(ok({"-b", "1", "-c"}, cli));
        CHECK_FALSE(ok({"1", "-a"}, cli));
    };

    SECTION("opt_value")    { check(opt_value(match::prefix_not("-"), "x")); }
    SECTION("opt_values")   { check(opt_values(match::prefix_not("-"), "x")); }
    SECTION("opt_word")     { check(opt_word("x")); }
    SECTION("opt_words")    { check(opt_words("x")); }
    SECTION("opt_number")   { check(opt_number("x")); }
    SECTION("opt_numbers")  { check(opt_numbers("x")); }
    SECTION("opt_integer")  { check(opt_integer("x")); }
    SECTION("opt_integers") { check(opt_integers("x")); }
    SECTION("filter") {
        check(opt_value(match::integers{}, "x"));
        check(opt_values(match::integers{}, "x"));
    }
}


//-------------------------------------------------------------------
TEST_CASE("properties of parameters as listed in the README", "[blocking]")
{
    using namespace clipp;

    const auto check = [](const parameter& p, bool required, bool positional,
                          bool repeatable)
    {
        INFO(debug::doc_label(p));
        CHECK(p.required() == required);
        CHECK(p.blocking() == positional);
        CHECK(p.repeatable() == repeatable);
    };

    std::vector<std::string> vs;
    check(command("push"),              true,  true,  false);
    check(required("-f", "--file"),     true,  false, false);
    check(option("-a", "--all", "-A"),  false, false, false);
    check(value("file"),                true,  true,  false);
    check(values("file"),               true,  true,  true );
    check(opt_value("file"),            false, true,  false);
    check(opt_values("file"),           false, true,  true );
    check(any_other(vs),                false, false, true );
    check(any(match::nonempty, vs),     false, false, true );
    check(word("w"),                    true,  true,  false);
    check(words("w"),                   true,  true,  true );
    check(number("n"),                  true,  true,  false);
    check(numbers("n"),                 true,  true,  true );
    check(integer("n"),                 true,  true,  false);
    check(integers("n"),                true,  true,  true );
}


//-------------------------------------------------------------------
TEST_CASE("sequence of optional values", "[blocking]")
{
    using namespace clipp;

    int a = 0, b = 0, c = 0;
    const auto cli = (opt_value("a", a), opt_value("b", b), value("c", c));

    //required value takes precedence, if there are not enough arguments
    CHECK(ok({"1"}, cli));
    CHECK((a == 0 && b == 0 && c == 1));

    CHECK(ok({"1", "2"}, cli));
    CHECK((a == 1 && b == 0 && c == 2));

    CHECK(ok({"1", "2", "3"}, cli));
    CHECK((a == 1 && b == 2 && c == 3));

    CHECK_FALSE(ok({"1", "2", "3", "4"}, cli));
    CHECK_FALSE(ok({}, cli));
}


//-------------------------------------------------------------------
TEST_CASE("repeatable values followed by values", "[blocking]")
{
    using namespace clipp;

    std::vector<std::string> in;
    std::string out;
    const auto cli = (command("cp"), values("in", in), value("out", out));

    CHECK(ok({"cp", "a", "b", "c"}, cli));
    CHECK(in == (std::vector<std::string>{"a", "b"}));
    CHECK(out == "c");

    CHECK_FALSE(ok({"cp", "a"}, cli));
}


//-------------------------------------------------------------------
TEST_CASE("repeatable positional values must not be interrupted", "[blocking]")
{
    using namespace clipp;
    const auto cli = (option("-a"), values("file"), option("-b"));

    CHECK(ok({"1", "2", "-b"}, cli));
    CHECK(ok({"-a", "1", "2"}, cli));
    CHECK_FALSE(ok({"1", "-b", "2"}, cli));
}


//-------------------------------------------------------------------
TEST_CASE("option values must directly follow their flag", "[blocking]")
{
    using namespace clipp;
    const auto cli = (option("-n") & opt_value("times"), option("-a"));

    CHECK(ok({"-n"}, cli));
    CHECK(ok({"-n", "5"}, cli));
    CHECK(ok({"-n", "-a"}, cli));
    CHECK(ok({"-a", "-n", "5"}, cli));
    CHECK(ok({"-n", "5", "-a"}, cli));

    CHECK_FALSE(ok({"5"}, cli));
    CHECK_FALSE(ok({"-n", "-a", "5"}, cli));
}


//-------------------------------------------------------------------
TEST_CASE("greedy values", "[greedy]")
{
    using namespace clipp;
    std::string f;

    SECTION("not greedy") {
        const auto cli = (option("-a"), option("-f") & value("filename", f), option("-b"));
        CHECK(ok({"-f", "x", "-b"}, cli));
        CHECK_FALSE(ok({"-f", "-b"}, cli));
        CHECK_FALSE(ok({"-b", "-f", "-a"}, cli));
    }
    SECTION("greedy") {
        const auto cli = (option("-a"), option("-f") & !value("filename", f), option("-b"));
        CHECK(ok({"-f", "-b"}, cli));
        CHECK(f == "-b");
        CHECK(ok({"-b", "-f", "-a"}, cli));
        CHECK(f == "-a");
        CHECK(ok({"-f", "-f"}, cli));
        CHECK(f == "-f");
    }
    SECTION("greedy with filter") {
        const auto cli = (
            (command("A"),
             option("-f") & !value(match::prefix_not("-"), "filename", f),
             option("-b")) |
            (command("B"), option("-x"))
        );
        CHECK(ok({"A", "-f", "B"}, cli));
        CHECK(f == "B");
        CHECK_FALSE(ok({"A", "-f", "-b"}, cli));
    }
}


//-------------------------------------------------------------------
TEST_CASE("catch-all parameters only match what nothing else does", "[any]")
{
    using namespace clipp;
    std::vector<std::string> other;
    std::string file;
    const auto cli = (any_other(other), option("-a"),
                      value(match::prefix_not("-"), "file", file));

    CHECK(ok({"-a", "-?", "f"}, cli));
    CHECK(file == "f");
    CHECK(other == (std::vector<std::string>{"-?"}));
}
