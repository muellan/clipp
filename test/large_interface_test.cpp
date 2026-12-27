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
    group modes;
    modes.exclusive(true);
    for(std::size_t i = 0; i < in.size(); ++i) {
        modes.push_back(group(option("--in") & value("in", in[i]),
                              option("--common"),
                              required("--mode" + to_string(i))));
    }
    const auto cli = group(modes);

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
