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

/*****************************************************************************
 *
 * parsing problems that were reported at https://github.com/muellan/clipp
 * tags contain the issue numbers
 *
 *****************************************************************************/

namespace {

using strings = std::vector<std::string>;

bool ok(std::initializer_list<const char*> args, const clipp::group& cli) {
    return bool(clipp::parse(args, cli));
}

std::string usage(const clipp::group& cli) {
    using namespace clipp;
    return usage_lines(cli, "exe", doc_formatting{}.first_column(0)).str();
}

} // namespace


//-------------------------------------------------------------------
TEST_CASE("alternative sequences of values", "[issues][issue 15]")
{
    using namespace clipp;
    std::string foo, bar;
    const auto cli = value("bar", bar) | (value("foo", foo), value("bar", bar));

    CHECK(ok({"b"}, cli));
    CHECK((foo == "" && bar == "b"));

    CHECK(ok({"f", "b"}, cli));
    CHECK((foo == "f" && bar == "b"));

    CHECK_FALSE(ok({}, cli));
    CHECK_FALSE(ok({"f", "b", "x"}, cli));
}


//-------------------------------------------------------------------
TEST_CASE("optional alternatives are marked as optional", "[issues][issue 17][usage]")
{
    using namespace clipp;
    CHECK(usage((option("-b") & integer("size")) | option("-a")) ==
          "exe [(-b <size>) | -a]");
    CHECK(usage(option("-a") | option("-b")) == "exe [-a|-b]");
    CHECK(usage(required("-a") | option("-b")) == "exe (-a|-b)");
}


//-------------------------------------------------------------------
TEST_CASE("nested commands with optional flag", "[issues][issue 26]")
{
    using namespace clipp;
    std::string v;
    const auto cli = command("help") | command("cmd1") |
        ((command("cmd2") | command("cmd3")), option("-o") & value("v", v));

    CHECK(ok({"help"}, cli));
    CHECK(ok({"cmd1"}, cli));
    CHECK(ok({"cmd2"}, cli));
    CHECK(ok({"cmd3"}, cli));
    CHECK(ok({"cmd2", "-o", "x"}, cli));
    CHECK(v == "x");
    CHECK(ok({"cmd3", "-o", "y"}, cli));
    CHECK(v == "y");
    CHECK_FALSE(ok({"cmd1", "-o", "x"}, cli));
    CHECK_FALSE(ok({"help", "cmd2"}, cli));
}


//-------------------------------------------------------------------
TEST_CASE("single joinable and repeatable flag", "[issues][issue 28][joinable]")
{
    using namespace clipp;
    int verbosity = 0;

    const auto check = [&](const group& cli) {
        verbosity = 0;
        CHECK(ok({"-v"}, cli));
        CHECK(verbosity == 1);

        verbosity = 0;
        CHECK(ok({"-vvv"}, cli));
        CHECK(verbosity == 3);

        verbosity = 0;
        CHECK(ok({"-v", "-vv"}, cli));
        CHECK(verbosity == 3);

        CHECK_FALSE(ok({"-vx"}, cli));
    };

    check(joinable(repeatable(option("-v").call(increment(verbosity)))));
    check(joinable(option("-v").repeatable(true).call(increment(verbosity))));
    check(joinable(option("-v", "--verbose").repeatable(true).call(increment(verbosity))));
    check((option("-x"), joinable(repeatable(option("-v").call(increment(verbosity))))));
}


//-------------------------------------------------------------------
TEST_CASE("command can be left out", "[issues][issue 31]")
{
    using namespace clipp;
    const auto opts = (option("-i", "--input") & value("data"),
                       option("-v", "--verb") & opt_value("level"));
    const auto cmds = command("cmd1") | command("find") | command("help");
    const auto cli = group{(cmds, opts) | opts};

    CHECK(ok({}, cli));
    CHECK(ok({"-v"}, cli));
    CHECK(ok({"-v", "3", "-i", "x"}, cli));
    CHECK(ok({"-i", "x"}, cli));
    CHECK(ok({"cmd1"}, cli));
    CHECK(ok({"find", "-i", "x"}, cli));
    CHECK_FALSE(ok({"-i", "x", "find"}, cli));
}


//-------------------------------------------------------------------
TEST_CASE("arguments after separator", "[issues][issue 34]")
{
    using namespace clipp;
    int n = 0;
    std::string exe;
    strings args;

    SECTION("prefix of argument is not mistaken for separator") {
        const auto cli = (option("-n") & value("count", n), value("exe", exe),
                          option("--") & opt_values("args", args));

        CHECK(ok({"-n", "10", "prog", "--", "--another-flag", "-a"}, cli));
        CHECK((n == 10 && exe == "prog"));
        CHECK(args == (strings{"--another-flag", "-a"}));
    }
    SECTION("greedy values match everything") {
        const auto cli = (option("-n") & value("count", n), value("exe", exe),
                          option("--") & !opt_values("args", args));

        CHECK(ok({"prog", "--", "-n", "--", "5"}, cli));
        CHECK(args == (strings{"-n", "--", "5"}));
    }
}


//-------------------------------------------------------------------
TEST_CASE("groups with a single parameter have a title", "[issues][issue 24][documentation]")
{
    using namespace clipp;
    const auto cli = (
        "group 1" % group(option("-a") % "option a"),
        "group 2" % (option("-b") % "option b", option("-c") % "option c")
    );

    const auto fmt = doc_formatting{}.first_column(0).doc_column(8).indent_size(2);

    CHECK(documentation(cli, fmt).str() ==
          "group 1\n"
          "  -a    option a\n"
          "\n"
          "group 2\n"
          "  -b    option b\n"
          "  -c    option c");
}


//-------------------------------------------------------------------
TEST_CASE("option value is set despite unknown or missing arguments", "[issues][issue 38]")
{
    using namespace clipp;
    std::string file;
    bool help = false, install = false, remove = false;

    const auto cli = (
        "General:" % (
            (option("-c", "--config") & value("file name", file)) % "config file",
            option("-h", "--help").set(help) % "help"
        ),
        "Commands:" % (
            command("service") % "service control",
            (option("-I").set(install) % "install") |
            (option("-R").set(remove) % "remove")
        )
    );

    CHECK(ok({"service", "-c", "f"}, cli));
    CHECK(file == "f");

    //program name is not removed from the list of arguments
    file.clear();
    CHECK_FALSE(ok({"prog", "service", "-c", "f"}, cli));
    CHECK(file == "f");

    //command is missing
    file.clear();
    CHECK_FALSE(ok({"-c", "f"}, cli));
    CHECK(file == "f");
}


//-------------------------------------------------------------------
TEST_CASE("values that look like or start with commands", "[issues][issue 41]")
{
    using namespace clipp;
    std::string target, spec;

    const auto run = ("run options" % (
        command("run"),
        value("input", target),
        option("--test_spec") & value("wildcard pattern", spec)
    )) | command("help");

    CHECK(ok({"run", "some_file", "--test_spec", "something"}, run));
    CHECK(ok({"run", "some_file", "--test_spec", "run_something"}, run));
    CHECK((target == "some_file" && spec == "run_something"));

    const auto help = command("add") | command("run") |
                      (command("help") & opt_value("command", target));
    CHECK(ok({"help", "run"}, help));
    CHECK(target == "run");
    CHECK(ok({"help"}, help));
}


//-------------------------------------------------------------------
TEST_CASE("order of alternatives doesn't matter", "[issues][issue 42]")
{
    using namespace clipp;
    std::string device;
    const auto help = command("help");
    const auto list = command("devicelist");
    const auto info = (command("deviceinfo"), value("device", device));

    for(const auto& cli : {group{help | list | info}, group{help | info | list},
                           group{info | help | list}, group{info | list | help}})
    {
        device.clear();
        CHECK(ok({"deviceinfo", "foo"}, cli));
        CHECK(device == "foo");
        CHECK(ok({"devicelist"}, cli));
        CHECK(ok({"help"}, cli));
        CHECK_FALSE(ok({"deviceinfo"}, cli));
        CHECK_FALSE(ok({"help", "foo"}, cli));
    }
}


//-------------------------------------------------------------------
TEST_CASE("nested alternative commands with values", "[issues][issue 43]")
{
    using namespace clipp;
    std::string in, out;
    bool verbose = false;

    const auto cli = one_of(
        (option("-v", "--verbose").set(verbose),
         one_of(
            command("compress") | command("decompress"),
            (command("convert"), value("in", in), value("out", out)),
            (command("info"), value("in", in))
        )),
        option("--help")
    );

    CHECK(ok({"compress"}, cli));
    CHECK(ok({"-v", "decompress"}, cli));
    CHECK(ok({"info", "a"}, cli));
    CHECK(in == "a");
    CHECK(ok({"-v", "convert", "b", "c"}, cli));
    CHECK((verbose && in == "b" && out == "c"));
    CHECK(ok({"--help"}, cli));

    CHECK_FALSE(ok({"convert", "a"}, cli));
    CHECK_FALSE(ok({"--help", "info", "a"}, cli));
}


//-------------------------------------------------------------------
TEST_CASE("repeatable group of required flag and value", "[issues][issue 44][issue 46]")
{
    using namespace clipp;
    std::vector<int> ids;
    const auto cli = repeatable(required("-l") & value("lines", ids));

    CHECK(ok({"-l", "0"}, cli));
    CHECK(ids == (std::vector<int>{0}));

    ids.clear();
    CHECK(ok({"-l", "0", "-l", "1", "-l", "2"}, cli));
    CHECK(ids == (std::vector<int>{0,1,2}));

    CHECK_FALSE(ok({"-l", "0", "1", "2"}, cli));
    CHECK_FALSE(ok({"-l", "0", "-l"}, cli));
    CHECK_FALSE(ok({"-l"}, cli));
    CHECK_FALSE(ok({}, cli));
}


//-------------------------------------------------------------------
TEST_CASE("repeatable group with repeatable values", "[issues][issue 48]")
{
    using namespace clipp;
    strings all;
    const auto cli = repeatable(
        option("-f", "--func") & value("typedef").call([&](const char* s) {
            all.push_back(std::string("f:") + s); }) &
        values("args", all));

    CHECK(ok({"-f", "a", "0", "1", "2", "-f", "b", "0", "1", "-f", "c", "4"}, cli));
    CHECK(all == (strings{"f:a", "0", "1", "2", "f:b", "0", "1", "f:c", "4"}));
}


//-------------------------------------------------------------------
TEST_CASE("options between command and required value", "[issues][issue 50]")
{
    using namespace clipp;
    std::string palette, image;
    bool hicolor = false;
    const auto cli = (
        command("dither"),
        option("--palette") & value("palette", palette),
        option("--hicolor").set(hicolor),
        option("--error-diffusion"),
        value("image", image)
    );

    CHECK(ok({"dither", "i.jpg"}, cli));
    CHECK(image == "i.jpg");
    CHECK(ok({"dither", "--palette", "x", "j.jpg"}, cli));
    CHECK((palette == "x" && image == "j.jpg"));
    CHECK(ok({"dither", "--hicolor", "--palette", "x", "--error-diffusion", "j"}, cli));
    CHECK(hicolor);

    CHECK_FALSE(ok({"dither"}, cli));
    //'image' is positional
    CHECK_FALSE(ok({"dither", "i.jpg", "--palette", "x"}, cli));
}


//-------------------------------------------------------------------
TEST_CASE("numbers with leading decimal point", "[issues][issue 56][values]")
{
    using namespace clipp;
    double a = 0, b = 0;
    const auto cli = (command("foo"), opt_value("a", a) & opt_value("b", b));

    CHECK(ok({"foo", ".1", ".2"}, cli));
    CHECK((a == .1 && b == .2));

    CHECK(ok({"foo", "5", ".25"}, cli));
    CHECK((a == 5 && b == .25));

    CHECK(ok({"foo", "-5", "-.25"}, cli));
    CHECK((a == -5 && b == -.25));

    CHECK(ok({".5"}, group{number("a", a)}));
    CHECK(a == .5);
}


//-------------------------------------------------------------------
TEST_CASE("alternative commands with and without values", "[issues][issue 60]")
{
    using namespace clipp;
    int i = 0;
    const auto cli = command("a") | command("b") | (command("c") & value("i", i));

    CHECK(ok({"a"}, cli));
    CHECK(ok({"b"}, cli));
    CHECK(ok({"c", "123"}, cli));
    CHECK(i == 123);
    CHECK_FALSE(ok({"c"}, cli));
    CHECK_FALSE(ok({"a", "123"}, cli));
}


//-------------------------------------------------------------------
TEST_CASE("unknown flag in front of positional value", "[issues][issue 69][any]")
{
    using namespace clipp;
    std::string dir;
    strings invalid;
    const auto cli = (
        option("--help"),
        option("-J", "--threads") & value("n"),
        value(match::prefix_not("-"), "dir", dir),
        any_other(invalid)
    );

    //nothing can match before a required, positional value
    CHECK_FALSE(ok({"--garbage", "dir"}, cli));

    CHECK(ok({"dir", "--garbage"}, cli));
    CHECK(dir == "dir");
    CHECK(invalid == (strings{"--garbage"}));

    dir.clear();
    invalid.clear();
    const auto cli2 = (
        any(match::prefix("-"), invalid),
        option("--help"),
        value(match::prefix_not("-"), "dir", dir)
    );
    CHECK(ok({"--garbage", "dir"}, cli2));
    CHECK(dir == "dir");
    CHECK(invalid == (strings{"--garbage"}));
}


//-------------------------------------------------------------------
TEST_CASE("positional parameters in repeatable groups", "[issues][issue 79]")
{
    using namespace clipp;
    int as = 0, bs = 0, cs = 0;
    const auto cli =
        repeatable(required("--a").call(increment(as)) & option("--c").call(increment(cs))) |
        repeatable(required("--b").call(increment(bs)) & option("--c").call(increment(cs)));

    CHECK(ok({"--a", "--a"}, cli));
    CHECK(as == 2);
    CHECK(ok({"--a", "--c", "--a"}, cli));
    CHECK((as == 4 && cs == 1));
    CHECK(ok({"--b", "--c", "--b", "--b", "--c"}, cli));
    CHECK((bs == 3 && cs == 3));

    CHECK_FALSE(ok({"--a", "--b"}, cli));
    CHECK_FALSE(ok({"--a", "--c", "--c"}, cli));
}


//-------------------------------------------------------------------
TEST_CASE("README: listing numbers", "[joinable][readme]")
{
    using namespace clipp;
    std::vector<double> nums;
    const auto cli = joinable(repeatable(option(","), opt_number("number", nums)));

    const auto check = [&](std::initializer_list<const char*> args,
                           const std::vector<double>& expected)
    {
        INFO(to_string(args));
        nums.clear();
        CHECK(ok(args, cli));
        CHECK(nums == expected);
    };

    check({"1"}, {1});
    check({"1", "2", "3"}, {1,2,3});
    check({"1", ",", "2"}, {1,2});
    check({"1", ",", "2", ",", "3"}, {1,2,3});
    check({"1,", "2,", "3"}, {1,2,3});
    check({"1", ",2", ",3"}, {1,2,3});
    check({"1,2"}, {1,2});
    check({"1,2,3"}, {1,2,3});
    check({"1.1", ",", "2"}, {1.1,2});
    check({"1,2.3,4.5"}, {1,2.3,4.5});
    check({"1,2,3", "4.2", "5,6", "2", "7.1,8.23,9"}, {1,2,3,4.2,5,6,2,7.1,8.23,9});
    check({"1,2", "3"}, {1,2,3});
    check({"1,"}, {1});

    CHECK_FALSE(ok({"1,x"}, cli));

    //number is required in each cycle
    const auto strict = joinable(repeatable(option(","), number("number", nums)));
    CHECK(ok({"1,2"}, strict));
    CHECK_FALSE(ok({"1,"}, strict));
}
