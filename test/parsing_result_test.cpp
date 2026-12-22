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
/** @brief short description of a parsing result, e.g.
 *         "-n=-n 5=<times> -a=-a:conflict x=? !<file>@2" */
std::string summary(const clipp::parsing_result& res)
{
    std::ostringstream os;
    const auto label = [](const clipp::parameter* p) {
        return !p ? std::string("?") :
               !p->flags().empty() ? p->flags().front() : "<" + p->label() + ">";
    };
    const char* sep = "";
    for(const auto& m : res) {
        os << sep << m.arg() << "=" << label(m.param());
        if(m.blocked())    os << ":blocked";
        if(m.conflict())   os << ":conflict";
        if(m.bad_repeat()) os << ":bad_repeat";
        sep = " ";
    }
    for(const auto& m : res.missing()) {
        os << sep << "!" << label(m.param()) << "@" << m.after_index();
        sep = " ";
    }
    return os.str();
}

//-------------------------------------------------------------------
std::string summary(std::initializer_list<const char*> args,
                    const clipp::group& cli)
{
    return summary(clipp::parse(args, cli));
}

} // namespace


//-------------------------------------------------------------------
TEST_CASE("parsing result maps arguments to parameters", "[result]")
{
    using namespace clipp;

    auto cli = (
        command("push"),
        option("-n", "--repeat") & value("times"),
        values("file")
    );

    const auto res = parse({"push", "--repeat", "3", "a", "b"}, cli);

    CHECK(bool(res));
    CHECK_FALSE(res.any_error());
    CHECK(res.unmapped_args_count() == 0);
    CHECK(res.missing().empty());

    std::vector<int> indices;
    std::vector<std::size_t> repeats;
    for(const auto& m : res) {
        indices.push_back(m.index());
        repeats.push_back(m.repeat());
        CHECK_FALSE(m.any_error());
    }
    CHECK(indices == (std::vector<int>{0,1,2,3,4}));
    CHECK(repeats == (std::vector<std::size_t>{0,0,0,0,1}));
    CHECK(summary(res) == "push=push --repeat=-n 3=<times> a=<file> b=<file>");
}


//-------------------------------------------------------------------
TEST_CASE("argument indices of main() start at 1", "[result]")
{
    using namespace clipp;

    std::string arg0 = "exe", arg1 = "-a", arg2 = "x";
    char* argv[] = {&arg0[0], &arg1[0], &arg2[0], nullptr};

    int unexpected = -1;
    auto cli = (option("-a"), option("-b").if_missing([]{}),
                any_other([]{}).if_repeated([&](int i){ unexpected = i; }));

    const auto res = parse(3, argv, cli);
    REQUIRE(std::distance(res.begin(), res.end()) == 2);
    CHECK(res.begin()->index() == 1);
    CHECK((res.begin()+1)->index() == 2);
    CHECK(unexpected == -1);

    const auto none = parse(1, argv, cli);
    CHECK(bool(none));
    CHECK(none.begin() == none.end());
    CHECK(bool(parse(0, argv, cli)));
}


//-------------------------------------------------------------------
TEST_CASE("parsing errors are reported", "[result][errors]")
{
    using namespace clipp;

    SECTION("unknown argument") {
        const auto cli = group{option("-a")};
        const auto res = parse({"-a", "x"}, cli);
        CHECK(res.any_error());
        CHECK(res.unmapped_args_count() == 1);
        CHECK(summary(res) == "-a=-a x=?");
    }

    SECTION("missing parameters") {
        auto cli = (required("-i") & value("in"), required("-o") & value("out"));

        CHECK(summary({"-i", "x"}, cli) == "-i=-i x=<in> !-o@-1 !<out>@-1");
        CHECK(summary({"-i"}, cli) == "-i=-i !<in>@0 !-o@-1 !<out>@-1");
        CHECK(summary({"-i", "x", "-o"}, cli) == "-i=-i x=<in> -o=-o !<out>@2");
        CHECK(summary({"-i", "-o", "x"}, cli) == "-i=-i -o=-o x=<out> !<in>@0");
    }

    SECTION("optional parameters are never missing") {
        auto cli = (option("-n") & value("times"), opt_value("x"), opt_values("y"));
        CHECK(bool(parse({}, cli)));
    }

    SECTION("bad repetition") {
        const auto cli = (option("-a"), option("-b"));
        const auto res = parse({"-a", "-b", "-a"}, cli);
        CHECK(res.any_bad_repeat());
        CHECK(summary(res) == "-a=-a -b=-b -a=-a:bad_repeat");
    }

    SECTION("bad repetition of option with value") {
        auto cli = (option("-n") & value("times"), option("-b"));
        CHECK(summary({"-n", "1", "-n", "2"}, cli) ==
              "-n=-n 1=<times> -n=-n:bad_repeat 2=<times>:bad_repeat");
    }

    SECTION("conflicting alternatives") {
        const auto cli = option("-a") | option("-b");
        const auto res = parse({"-a", "-b"}, cli);
        CHECK(res.any_conflict());
        CHECK(summary(res) == "-a=-a:conflict -b=-b:conflict");
    }

    SECTION("blocked parameters") {
        const auto cli = (value(match::prefix_not("-"), "file"), option("-b"));
        const auto res = parse({"-b", "x"}, cli);
        CHECK(res.any_blocked());
        CHECK(res.begin()->blocked());
    }
}


//-------------------------------------------------------------------
TEST_CASE("error event handlers are called with argument index", "[errors]")
{
    using namespace clipp;

    std::string file = "default.txt";
    int repeated = -1, missing = -1, blocked = -1, conflicted = -1;

    //README: "(Error) Event Handlers"
    auto cli = required("-nof").set(file,"") |
               (required("-f") &
                value(match::prefix_not("-"), "file", file)
                    .if_repeated  ([&](int i) { repeated = i; })
                    .if_missing   ([&](int i) { missing = i; })
                    .if_blocked   ([&](int i) { blocked = i; })
                    .if_conflicted([&](int i) { conflicted = i; }));

    SECTION("no error") {
        CHECK(bool(parse({"-f", "x"}, cli)));
        CHECK(file == "x");
        CHECK(repeated == -1);
        CHECK(missing == -1);
        CHECK(blocked == -1);
        CHECK(conflicted == -1);
    }
    SECTION("other alternative") {
        CHECK(bool(parse({"-nof"}, cli)));
        CHECK(file == "");
        CHECK(missing == -1);
    }
    SECTION("missing") {
        CHECK_FALSE(parse({"-f"}, cli));
        CHECK(missing == 0);
    }
    SECTION("blocked") {
        CHECK_FALSE(parse({"x"}, cli));
        CHECK(blocked == 0);
        CHECK(file == "default.txt");
    }
    SECTION("conflict") {
        CHECK_FALSE(parse({"-f", "x", "-nof"}, cli));
        CHECK(conflicted == 1);
        CHECK(file == "default.txt");
    }
}


//-------------------------------------------------------------------
TEST_CASE("handlers without index parameter", "[errors]")
{
    using namespace clipp;
    int repeats = 0, misses = 0;
    auto cli = (option("-a").if_repeated([&]{ ++repeats; }),
                value("x").if_missing([&]{ ++misses; }));

    parse({"-a", "-a", "-a"}, cli);
    CHECK(repeats == 2);
    CHECK(misses == 1);
}


//-------------------------------------------------------------------
TEST_CASE("parser can be fed step by step", "[result]")
{
    using namespace clipp;

    const auto cli = (option("-n") & integer("times"), value("file"));

    parser parse{cli};
    CHECK(parse.valid());
    CHECK(parse.missed().size() == 1);

    CHECK(parse("-n"));
    CHECK(parse.missed().size() == 2);
    CHECK(parse("12"));
    CHECK(parse("f"));
    CHECK(parse.missed().empty());
    CHECK(parse.valid());
    CHECK(parse.parse_count() == 3);

    CHECK_FALSE(parse("unknown"));
    CHECK_FALSE(parse.valid());
    CHECK(parse.args().size() == 4);
    CHECK(parse.args().back().any_error());
}


//-------------------------------------------------------------------
TEST_CASE("actions are only executed for valid matches", "[result][actions]")
{
    using namespace clipp;
    bool a = false, b = false;
    int n = 0;
    auto cli = (option("-a").set(a), option("-b").set(b), option("-n") & value("n", n));

    CHECK_FALSE(parse({"-a", "?", "-n", "5"}, cli));
    CHECK(a);
    CHECK_FALSE(b);
    CHECK(n == 5);
}


//-------------------------------------------------------------------
TEST_CASE("parse overloads", "[result]")
{
    using namespace clipp;
    std::vector<std::string> v;
    const auto cli = group{values("x", v)};

    const std::vector<std::string> args {"1", "2"};
    CHECK(bool(parse(args, cli)));
    CHECK(bool(parse(args.begin(), args.end(), cli)));
    CHECK(bool(parse({"3"}, cli)));
    CHECK(v == (std::vector<std::string>{"1", "2", "1", "2", "3"}));
}


//-------------------------------------------------------------------
TEST_CASE("large number of arguments", "[result]")
{
    using namespace clipp;
    std::vector<std::string> v;
    int n = 0;
    auto cli = (option("-n") & value("n", n), values("file", v), option("-x"));

    std::vector<std::string> args {"-n", "3"};
    args.resize(20000, "file");
    args.push_back("-x");

    CHECK(bool(parse(args, cli)));
    CHECK(v.size() == 19998);
}


//-------------------------------------------------------------------
TEST_CASE("empty groups", "[groups]")
{
    using namespace clipp;

    CHECK(bool(parse({}, group{})));
    CHECK_FALSE(parse({"x"}, group{}));

    bool a = false;
    auto cli = (option("-a").set(a), group{}, value("x"), group{group{}});
    CHECK(bool(parse({"-a", "1"}, cli)));
    CHECK(a);
    CHECK_FALSE(parse({"-a"}, cli));
    CHECK(usage_lines(cli, "exe", doc_formatting{}.first_column(0)).str()
          == "exe [-a] <x>");
    CHECK(usage_lines(group{}, "exe", doc_formatting{}.first_column(0)).str()
          == "exe ");
    CHECK(documentation(group{}).str() == "");

    auto alternatives = group{command("a"), group{}.exclusive(true)}.exclusive(true);
    CHECK(bool(parse({"a"}, alternatives)));
}


//-------------------------------------------------------------------
TEST_CASE("group members can be replaced", "[groups]")
{
    using namespace clipp;
    auto g = group{option("-a"), group{option("-b"), option("-c")}};

    auto& self = g[0];
    g[0] = self;
    CHECK(g[0].as_param().flags().front() == "-a");

    g[1] = g[1].as_group()[1];
    REQUIRE(g[1].is_param());
    CHECK(g[1].as_param().flags().front() == "-c");
}
