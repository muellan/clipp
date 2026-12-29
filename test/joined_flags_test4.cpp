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

using strings = std::vector<std::string>;

//-------------------------------------------------------------------
struct active {
    active() = default;
    active(bool a_, bool b_, bool c_, bool d_):
        a{a_}, b{b_}, c{c_}, d{d_}
    {}
    bool a = false, b = false, c = false, d = false;

    friend bool operator == (const active& x, const active& y) noexcept {
        return x.a == y.a && x.b == y.b && x.c == y.c && x.d == y.d;
    }

    friend std::ostream& operator << (std::ostream& os, const active& x) {
        return print_members(os, x.a, x.b, x.c, x.d);
    }
};


//-------------------------------------------------------------------
void test(std::initializer_list<const char*> args,
          const active& matches)
{
    using namespace clipp;
    active m;

    auto cli = joinable(
        option("-a").set(m.a),
        option("-b").set(m.b),
        option("-c").set(m.c),
        option("-d").set(m.d));

    run_wrapped_variants(args, cli,
              [&]{ m = active{}; },
              [&]{ CHECK(m == matches); });
}

} // namespace


//-------------------------------------------------------------------
TEST_CASE("four joinable flags with common prefix", "[joinable]")
{
    SECTION("valid arguments") {
        test({""}, active{});

        test({"-a"},           active{1,0,0,0});
        test({"-b"},           active{0,1,0,0});
        test({"-c"},           active{0,0,1,0});
        test({"-d"},           active{0,0,0,1});
        test({"-a","-b"},      active{1,1,0,0});
        test({"-c","-b"},      active{0,1,1,0});
        test({"-d","-a","-c"}, active{1,0,1,1});
        test({"-ab"},          active{1,1,0,0});
        test({"-ac"},          active{1,0,1,0});
        test({"-ad"},          active{1,0,0,1});
        test({"-abd"},         active{1,1,0,1});
        test({"-cab"},         active{1,1,1,0});
        test({"-abcd"},        active{1,1,1,1});
        test({"-cadb"},        active{1,1,1,1});
    }

    SECTION("invalid arguments") {
        test({"cxadb"},  active{});
        test({"-cxadb"}, active{});
        test({"--abc"},  active{});
        test({"--bca"},  active{});
        test({"-cab-"},  active{});
        test({"-c-ad-"}, active{});
    }
}


//-------------------------------------------------------------------
TEST_CASE("required flags can be split across joined arguments", "[joinable][required]")
{
    using namespace clipp;
    bool missingC = false;
    const auto cli = joinable(required("-a"), required("-b"),
                              required("-c").if_missing(set(missingC)));

    SECTION("valid arguments") {
        CHECK(parse({"-ab", "-c"}, cli));
        CHECK(parse({"-c", "-ab"}, cli));
        CHECK(parse({"-a", "-bc"}, cli));

        const auto four = joinable(required("-a"), required("-b"),
                                   required("-c"), required("-d"));
        CHECK(parse({"-ab", "-cd"}, four));
    }

    SECTION("missing flag") {
        const auto res = parse({"-ab"}, cli);
        CHECK_FALSE(res);
        CHECK(res.unmapped_args_count() == 0);
        CHECK(res.missing().size() == 1);
        CHECK(missingC);
    }

    SECTION("repeated flag") {
        const auto res = parse({"-ab", "-c", "-c"}, cli);
        CHECK_FALSE(res);
        CHECK(res.any_bad_repeat());
        CHECK(res.missing().empty());
    }
}


//-------------------------------------------------------------------
TEST_CASE("six required flags in three joined arguments", "[joinable][required]")
{
    using namespace clipp;
    strings matches;
    const auto cli = joinable(
        required("-a").set(matches), required("-b").set(matches),
        required("-c").set(matches), required("-d").set(matches),
        required("-e").set(matches), required("-f").set(matches));

    const strings expected{"-a", "-b", "-c", "-d", "-e", "-f"};
    int variant = 0;
    for(const auto& wrapped : wrapped_variants(cli)) {
        ++variant;
        CAPTURE(variant);
        matches.clear();
        CHECK(parse({"-ab", "-cd", "-ef"}, wrapped));
        CHECK(matches == expected);
    }
}


//-------------------------------------------------------------------
TEST_CASE("alternative matches for joined flags", "[joinable][alternatives]")
{
    using namespace clipp;

    SECTION("an exact flag takes precedence over a split") {
        bool ab = false;
        const auto cli = joinable(option("-ab").set(ab), required("-a"),
                                  required("-b"), required("-c"));
        const auto res = parse({"-ab", "-c"}, cli);
        CHECK_FALSE(res);
        CHECK(ab);
        CHECK(res.missing().size() == 2);
    }

    SECTION("only the shorter prefix completes the group") {
        bool ab = false;
        const auto cli = joinable(option("-ab").set(ab), option("-c"),
                                  required("-a"), required("-bc"));
        CHECK(parse({"-abc"}, cli));
        CHECK_FALSE(ab);
    }

    SECTION("later flags rule out the longest prefix") {
        strings matches;
        const auto cli = joinable(
            required("-ab").set(matches), required("-c").set(matches),
            option("-a").set(matches), option("-bc").set(matches));
        CHECK(parse({"-abc", "-ab", "-c"}, cli));
        CHECK(matches == (strings{"-a", "-bc", "-ab", "-c"}));
    }

    SECTION("joined flags or a positional value") {
        std::string file;
        const auto cli = joinable(required("-a"), required("-b"), required("-c"))
                       | value("file", file);
        CHECK(parse({"-ab"}, cli));
        CHECK(file == "-ab");
        file.clear();
        CHECK(parse({"-ab", "-c"}, cli));
        CHECK(file.empty());
    }

    SECTION("a list of values remains viable after a matching flag") {
        strings files;
        const auto cli = joinable(required("-a"), required("-b"), required("-c"))
                       | values("files", files);
        CHECK(parse({"-ab", "-c", "file"}, cli));
        CHECK(files == (strings{"-ab", "-c", "file"}));
    }
}


//-------------------------------------------------------------------
TEST_CASE("joined and separate flags select the same groups", "[joinable][alternatives]")
{
    using namespace clipp;
    strings calls;
    const auto a = joinable(
        option("-a").call([&]{ calls.emplace_back("A.a"); }),
        option("-b").call([&]{ calls.emplace_back("A.b"); }));
    const auto b = joinable(
        option("-a").call([&]{ calls.emplace_back("B.a"); }),
        option("-b").call([&]{ calls.emplace_back("B.b"); }),
        required("-d").call([&]{ calls.emplace_back("B.d"); }));

    const auto check = [&](const group& cli, const arg_list& args,
                           const strings& expected) {
        CAPTURE(args);
        calls.clear();
        CHECK(parse(args, cli));
        CHECK(calls == expected);
    };

    SECTION("exclusive groups") {
        const auto cli = a | b;
        check(cli, {"-ab"}, {"A.a", "A.b"});
        check(cli, {"-a", "-b", "-d"}, {"B.a", "B.b", "B.d"});
        check(cli, {"-ab", "-d"}, {"B.a", "B.b", "B.d"});
    }

    SECTION("compatible groups") {
        const auto cli = (a, b);
        check(cli, {"-a", "-b", "-d"}, {"A.a", "A.b", "B.d"});
        check(cli, {"-ab", "-d"}, {"A.a", "A.b", "B.d"});
    }
}
