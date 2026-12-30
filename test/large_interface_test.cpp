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

using std::to_string;

//-------------------------------------------------------------------
struct command_values {
    bool chosen = false;
    bool verbose = false;
    std::string in;
    std::vector<std::string> files;
};

//-------------------------------------------------------------------
/** @brief many commands with many options; all commands have the same flags */
clipp::group many_commands(std::vector<command_values>& targets)
{
    using namespace clipp;
    group commands;
    commands.exclusive(true);
    for(std::size_t i = 0; i < targets.size(); ++i) {
        auto& t = targets[i];
        group g;
        g.push_back(command("cmd" + to_string(i)).set(t.chosen));
        g.push_back(option("-v", "--verbose").set(t.verbose));
        g.push_back(option("--in") & value("in", t.in));
        for(int k = 0; k < 20; ++k) g.push_back(option("--opt" + to_string(k)));
        g.push_back(option("--only" + to_string(i)));
        g.push_back(opt_values("files", t.files));
        commands.push_back(std::move(g));
    }
    group cli;
    cli.push_back(std::move(commands));
    cli.push_back(option("-h", "--help"));
    return cli;
}

} // anonymous namespace


//-------------------------------------------------------------------
TEST_CASE("large interface: same flags in many commands", "[large]")
{
    std::vector<command_values> targets(60);
    const auto cli = many_commands(targets);

    const auto res = clipp::parse(
        {"cmd42", "--opt7", "-v", "--in", "x", "--only42", "a", "b"}, cli);

    CHECK(res);
    for(std::size_t i = 0; i < targets.size(); ++i) {
        CAPTURE(i);
        CHECK(targets[i].chosen == (i == 42));
        CHECK(targets[i].verbose == (i == 42));
        CHECK(targets[i].in == (i == 42 ? "x" : ""));
        CHECK(targets[i].files.size() == (i == 42 ? 2 : 0));
    }
}


//-------------------------------------------------------------------
TEST_CASE("large interface: errors", "[large]")
{
    std::vector<command_values> targets(60);
    const auto cli = many_commands(targets);

    SECTION("command is missing") {
        CHECK_FALSE(clipp::parse({"--only7"}, cli));
    }
    SECTION("missing value") {
        const auto res = clipp::parse({"cmd42", "--in"}, cli);
        CHECK_FALSE(res);
        CHECK(res.missing().size() == 1);
    }
    SECTION("repeated flag") {
        const auto res = clipp::parse({"cmd42", "-v", "-v"}, cli);
        CHECK_FALSE(res);
        CHECK(res.any_bad_repeat());
    }
}


//-------------------------------------------------------------------
TEST_CASE("large interface: command is only known after shared options", "[large]")
{
    using namespace clipp;
    std::vector<std::string> in(100);
    group cli;
    cli.exclusive(true);
    for(std::size_t i = 0; i < in.size(); ++i) {
        cli.push_back(group(option("--in") & value("in", in[i]),
                            option("--common"),
                            required("--mode" + to_string(i))));
    }

    CHECK(parse({"--common", "--in", "x", "--mode77"}, cli));
    for(std::size_t i = 0; i < in.size(); ++i) {
        CAPTURE(i);
        CHECK(in[i] == (i == 77 ? "x" : ""));
    }
}


//-------------------------------------------------------------------
TEST_CASE("large interface: only marked flags ignore case", "[large][nocase]")
{
    using namespace clipp;
    std::vector<int> hits(100, 0);
    group cli;
    for(int i = 0; i < 100; ++i) {
        auto& hit = hits[std::size_t(i)];
        cli.push_back(option("--Flag" + to_string(i)).nocase(i % 2 == 1)
                      .call([&hit]{ ++hit; }));
    }

    CHECK(parse({"--fLAG33", "--Flag34"}, cli));
    CHECK(hits[33] == 1);
    CHECK(hits[34] == 1);
    CHECK_FALSE(parse({"--fLAG34"}, cli));
    CHECK(hits[34] == 1);
}


//-------------------------------------------------------------------
TEST_CASE("joined flags: many ways to split an argument", "[large][joinable]")
{
    using namespace clipp;
    bool x = false, xa = false;
    //"xa" is tried first, but leaves an odd number of 'a's
    const auto cli = joinable(option("x").set(x), option("xa").set(xa),
        repeatable(option("aa")), repeatable(option("aaaa")));

    CHECK(parse({("x" + std::string(80, 'a')).c_str()}, cli));
    CHECK(x);
    CHECK_FALSE(xa);

    CHECK_FALSE(parse({(std::string(81, 'a')).c_str()}, cli));
}


//-------------------------------------------------------------------
TEST_CASE("joined flags: impossible endings do not exhaust the search", "[large][joinable]")
{
    using namespace clipp;
    auto ambiguous = joinable(
        option("-a").repeat(0, 32), option("-aa").repeat(0, 32),
        option("-aaa").repeat(0, 32), option("-aaaa").repeat(0, 32));
    const auto prefix = "-" + std::string(29, 'a');

    SECTION("only a later group can match the last flag") {
        const auto other = joinable(repeatable(option("-a")), required("-b"));
        const arg_list args{prefix + "b"};
        CHECK(parse(args, ambiguous | other));
        CHECK(parse(args, other | ambiguous));
        CHECK(parse(args, ambiguous | ambiguous | other));

        ambiguous.push_back(option("-B"));
        CHECK(parse(args, ambiguous | other));
    }
    SECTION("two flags of the same parameter share its repeat limit") {
        ambiguous.push_back(option("-b", "-c"));
        const auto other = joinable(repeatable(option("-a")), required("-b"), required("-c"));
        CHECK(parse({prefix + "bc"}, ambiguous | other));
    }
    SECTION("mutually exclusive flags cannot cover the same argument") {
        bool first = false;
        ambiguous.push_back(repeatable(option("-bc").set(first)) |
                            repeatable(option("-cb")));
        const auto other = joinable(repeatable(option("-a")), required("-b").repeat(2),
                                    required("-c").repeat(2));
        const arg_list args{prefix + "bccb"};
        CHECK(bool(parse(args, ambiguous | other)));
        CHECK(bool(parse(args, other | ambiguous)));
        CHECK_FALSE(first);
        CHECK(bool(parse({prefix + "bcbc"}, ambiguous | other)));
        CHECK(first);
    }
    SECTION("unrelated options do not hide a conflict in a large group") {
        for(int i = 0; i < 40; ++i) {
            ambiguous.push_back(option("--in" + to_string(i)) |
                                option("--out" + to_string(i)));
        }
        ambiguous.push_back(option("-b") | option("-c"));
        bool second = false;
        const auto other = joinable(repeatable(option("-a")), required("-b").set(second),
                                    required("-c"));
        CHECK(bool(parse({prefix + "bc"}, ambiguous | other)));
        CHECK(second);
    }
    SECTION("a long unambiguous ending can hide an impossible split") {
        ambiguous.push_back(option("-b", "-c"));
        ambiguous.push_back(option("-bb", "-cc"));
        ambiguous.push_back(option("-bc"));
        ambiguous.push_back(repeatable(option("-d")));
        const auto other = joinable(repeatable(option("-a")), required("-b").repeat(2),
            required("-c").repeat(2), repeatable(option("-d")));
        const arg_list args{prefix + "bbcc" + std::string(200, 'd')};
        CHECK(bool(parse(args, ambiguous | other)));
    }
    SECTION("the last flag exceeds the repeat limit shared by two aliases") {
        ambiguous.push_back(option("-b", "-c").repeat(0, 500));
        const auto other = joinable(repeatable(option("-a")), repeatable(option("-b")),
                                    required("-c"));
        CHECK(bool(parse({prefix + std::string(500, 'b') + "c"}, ambiguous | other)));
    }
    SECTION("a shared flag cannot match when both parameters are exhausted") {
        int hit = 0;
        ambiguous.push_back(option("-b", "-x").repeat(0, 2).set(hit, 1));
        ambiguous.push_back(option("-c", "-x").repeat(0, 2).set(hit, 1));
        ambiguous.push_back(repeatable(option("-d")));
        ambiguous.push_back(repeatable(option("-dd")));
        const auto other = joinable(repeatable(option("-a")), repeatable(option("-b")),
            repeatable(option("-c")), option("-x").set(hit, 2), repeatable(option("-d")));
        const auto cli = ambiguous | other;
        const auto tail = std::string(24, 'd');

        //"bbcc" exhausts both parameters, "bbc" leaves room for "-x"
        CHECK(bool(parse({prefix + "bbccx" + tail}, cli)));
        CHECK(hit == 2);
        hit = 0;
        CHECK(bool(parse({prefix + "bbcx" + tail}, cli)));
        CHECK(hit == 1);
    }
}


//-------------------------------------------------------------------
TEST_CASE("joined flags: backtracking preserves group priority", "[large][joinable]")
{
    using namespace clipp;
    bool first = false, second = false;
    //"-xa" leaves an odd number of 'a's
    auto slow = joinable(option("-x").set(first), option("-xa"),
        option("-aa").repeat(0, 32), option("-aaaa").repeat(0, 32),
        option("-aaaaaa").repeat(0, 32), option("-aaaaaaaa").repeat(0, 32));
    const auto fast = joinable(option("-x").set(second), repeatable(option("-a")),
        repeatable(option("-b").nocase(true)), repeatable(option("-c").nocase(true)));
    const auto prefix = "-x" + std::string(32, 'a');
    const auto longPrefix = "-x" + std::string(60, 'a');

    const auto check = [&](const std::string& arg) {
        first = second = false;
        CHECK(bool(parse({arg}, slow | fast)));
        CHECK(first);
        CHECK_FALSE(second);
    };

    SECTION("an impossible first split leaves a valid alternative") {
        check(longPrefix);
    }
    SECTION("unrelated joinable flags do not affect backtracking") {
        const auto unrelated = joinable(option("-y"), option("-z"));
        for(const auto& cli : {slow, slow | unrelated, unrelated | slow}) {
            first = false;
            CHECK(bool(parse({longPrefix}, cli)));
            CHECK(first);
        }
    }
    SECTION("joined flags take precedence over a positional value after backtracking") {
        std::string file;
        const auto input = value("file", file);
        CHECK(bool(parse({longPrefix}, slow | input)));
        CHECK(first);
        CHECK(file.empty());

        const auto cli = slow | group{input, required("-r")};
        const auto res = parse({longPrefix, "-r"}, cli);
        CHECK_FALSE(res);
        CHECK(res.any_conflict());
    }
    SECTION("a large group can match a case-insensitive alias after backtracking") {
        for(int i = 0; i < 40; ++i) slow.push_back(option("--opt" + to_string(i)));
        slow.push_back(option("--both", "-bc").nocase(true));
        check(longPrefix + "BC");
    }
    SECTION("the ending can be split in several ways") {
        slow.push_back(option("-bc").nocase(true));
        slow.push_back(option("-b", "-c").nocase(true));
        //"b" uses up the shared option, so "BC" must stay together
        for(const char* ending : {"bBC", "b-BC"}) {
            CAPTURE(ending);
            check(prefix + ending);
        }
    }
    SECTION("a new group cycle resets the repeat counts") {
        slow.push_back(repeatable(group{required("-b"), required("-c")}));
        check(prefix + "bcbc");
    }
    SECTION("a long ending can exceed the limit of the reverse check") {
        slow.push_back(repeatable(option("-b")));
        check(prefix + std::string(900, 'b'));
    }
}


//-------------------------------------------------------------------
TEST_CASE("large interface: same joinable flags in many groups", "[large][joinable]")
{
    using namespace clipp;
    group cli;
    int count = 0;
    for(int i = 0; i < 8; ++i) {
        cli.push_back(joinable(
            repeatable(option("-a").call([&]{ ++count; })),
            repeatable(option("-b").call([&]{ ++count; })),
            repeatable(option("-ab").call([&]{ count += 2; })),
            required("-c")));
    }
    //number of possible interpretations must not multiply the effort
    std::vector<std::string> args(4, "-abababab");
    CHECK_FALSE(parse(args, cli));

    for(int i = 0; i < 8; ++i) args.emplace_back("-c");
    count = 0;
    CHECK(parse(args, cli));
    CHECK(count == 32);
}


//-------------------------------------------------------------------
TEST_CASE("very long joined arguments", "[large][joinable]")
{
    using namespace clipp;

    const auto repeated = [](std::string s, const std::string& piece, int n) {
        for(int i = 0; i < n; ++i) s += piece;
        return s;
    };

    SECTION("flags") {
        int a = 0;
        int b = 0;
        const auto cli = joinable(repeatable(option("-a").call([&]{ ++a; })),
                                  repeatable(option("-b").call([&]{ ++b; })));

        CHECK(parse({repeated("-", "ab", 5000)}, cli));
        CHECK(a == 5000);
        CHECK(b == 5000);
        CHECK_FALSE(parse({repeated("-", "ab", 5000) + "x"}, cli));
        //must not crash
        CHECK_NOTHROW(parse({repeated("-", "ab", 15000)}, cli));
    }

    SECTION("flags with several possible splits") {
        const auto cli = joinable(repeatable(option("-a")),
                                  repeatable(option("-aa")), option("-b"));

        CHECK(parse({repeated("-", "a", 5000)}, cli));
        CHECK_FALSE(parse({repeated("-", "a", 5000) + "x"}, cli));
    }

    SECTION("sequence of values") {
        const auto one = [](const std::string& s) {
            return s.empty() || s[0] != '1' ? subrange{} : subrange{0,1};
        };
        int count = 0;
        const auto cli = option("-o") &
            values(one, "one", [&](const std::string&) { ++count; });

        CHECK(parse({repeated("-o", "1", 5000)}, cli));
        CHECK(count == 5000);
        CHECK_FALSE(parse({repeated("-o", "1", 5000) + "x"}, cli));

        //values that can't be reached anymore
        const auto blocked = (required("-r"), option("-x"),
            repeatable(value(one, "one")), repeatable(value(one, "two")));
        CHECK_FALSE(parse({"-y", repeated("", "1", 5000)}, blocked));
        CHECK_FALSE(parse({"-y", repeated("", "1", 5000) + "x"}, blocked));
    }
}
