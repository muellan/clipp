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

using std::string;

string usage(const clipp::group& cli) {
    using namespace clipp;
    return usage_lines(cli, "exe", doc_formatting{}.first_column(0)).str();
}

string docs(const clipp::group& cli) {
    using namespace clipp;
    return documentation(cli, doc_formatting{}.first_column(0).doc_column(8)).str();
}

} // namespace


//-------------------------------------------------------------------
TEST_CASE("README: quick reference", "[usage][readme]")
{
    using namespace clipp;
    bool a = false, b = false;
    int n = 0, k = 0;
    double x = 0.0, y = 0.0;
    std::vector<int> ids;

    CHECK(usage(group{option("-a", "--all").set(a)}) == "exe [-a]");
    CHECK(usage(group{option("--all", "-a", "--ALL").set(a)}) == "exe [--all]");
    CHECK(usage((option("-a").set(a), option("-b").set(b))) == "exe [-a] [-b]");
    CHECK(usage(group{required("-a").set(a)}) == "exe -a");
    CHECK(usage((option("-a").set(a), required("-b").set(b))) == "exe [-a] -b");
    CHECK(usage(option("-n", "--iter") & value("times", n)) == "exe [-n <times>]");
    CHECK(usage(option("-n", "--iter") & opt_value("times", n)) == "exe [-n [<times>]]");
    CHECK(usage(required("-n", "--iter") & value("times", n)) == "exe -n <times>");
    CHECK(usage(required("-n", "--iter") & opt_value("times", n)) == "exe -n [<times>]");
    CHECK(usage(option("-c") & value("x", x) & value("y", y)) == "exe [-c <x> <y>]");
    CHECK(usage(required("-c") & value("x", x) & value("y", y)) == "exe -c <x> <y>");
    CHECK(usage(required("-c") & value("x", x) & opt_value("y", y)) == "exe -c <x> [<y>]");
    CHECK(usage(option("-l") & values("lines", ids)) == "exe [-l <lines>...]");
    CHECK(usage(option("-l") & opt_values("lines", ids)) == "exe [-l [<lines>...]]");
    CHECK(usage(repeatable(option("-l") & value("lines", ids))) == "exe [-l <lines>]...");
    CHECK(usage(required("-l") & values("lines", ids)) == "exe -l <lines>...");
    CHECK(usage(required("-l") & opt_values("lines", ids)) == "exe -l [<lines>...]");
    CHECK(usage(repeatable(required("-l") & value("lines", ids))) == "exe (-l <lines>)...");
    CHECK(usage((command("fetch").set(k,1), option("-a").set(a))) == "exe fetch [-a]");
    CHECK(usage(command("init").set(k,0) | (command("fetch").set(k,1), option("-a").set(a)))
          == "exe (init | (fetch [-a]))");
    CHECK(usage(option("-a").set(a) | option("-b").set(b)) == "exe [-a|-b]");
    CHECK(usage(option("-m") & (required("a").set(a) | required("b").set(b)))
          == "exe [-m (a|b)]");
}


//-------------------------------------------------------------------
TEST_CASE("usage of optional positional values", "[usage]")
{
    using namespace clipp;

    CHECK(usage((opt_value("x"), option("-a"))) == "exe [<x>] [-a]");
    CHECK(usage(opt_value("a") & opt_value("b")) == "exe [<a>] [<b>]");
    CHECK(usage((command("a"), opt_value("x") | opt_value("y"))) == "exe a [<<x>|<y>>]");
    CHECK(usage((option("-a") | option("-b")) & value("x")) == "exe [(-a|-b) <x>]");
}


//-------------------------------------------------------------------
TEST_CASE("parameters without label are not part of usage lines", "[usage]")
{
    using namespace clipp;
    std::vector<string> v;

    CHECK(usage((option("-a"), any_other(v), value("x"), any_other(v))) == "exe [-a] <x>");
    CHECK(usage((option(""), option("-a"), (option("-b"), option("")))) == "exe [-a] [-b]");
}


//-------------------------------------------------------------------
TEST_CASE("column settings", "[formatting]")
{
    using namespace clipp;

    auto fmt = doc_formatting{};
    fmt.first_column(30);
    CHECK(fmt.first_column() == 30);
    CHECK(fmt.doc_column() == 30);

    fmt.last_column(25);
    CHECK(fmt.last_column() == 30);

    fmt.doc_column(5);
    CHECK(fmt.doc_column() == 30);

    fmt.first_column(-1);
    CHECK(fmt.first_column() == 0);
}


//-------------------------------------------------------------------
TEST_CASE("line wrapping", "[formatting]")
{
    using namespace clipp;
    const auto fmt = doc_formatting{}.first_column(2).doc_column(6).last_column(16);

    CHECK(documentation(group{option("-a") % "aaa bbb ccc ddd"}, fmt).str() ==
          "  -a  aaa bbb\n"
          "      ccc ddd");

    //line breaks within docstrings are preserved
    CHECK(documentation(group{option("-a") % "a\nb\n\nc"}, fmt).str() ==
          "  -a  a\n"
          "      b\n"
          "\n"
          "      c");

    //words that are longer than one line are not split
    CHECK(documentation(group{option("-a") % "aa bbbbbbbbbbbbbbbbbb c"}, fmt).str() ==
          "  -a  aa\n"
          "      bbbbbbbbbbbbbbbbbb\n"
          "      c");

    //long flags push documentation to next line
    CHECK(documentation(group{option("--long") % "aaa"}, fmt).str() ==
          "  --long\n"
          "      aaa");
}


//-------------------------------------------------------------------
TEST_CASE("newlines in docstrings can be ignored", "[formatting]")
{
    using namespace clipp;
    const auto fmt = doc_formatting{}.first_column(0).doc_column(4)
                                     .ignore_newline_chars(true);

    CHECK(documentation(group{option("-a") % "a\nb"}, fmt).str() == "-a  a b");
    const auto cli = (option("-a") % "text\n", option("-b") % "x");
    CHECK(documentation(cli, fmt).str().find("text") != string::npos);
}


//-------------------------------------------------------------------
TEST_CASE("documentation of groups", "[documentation]")
{
    using namespace clipp;

    SECTION("title of group with documented members") {
        CHECK(docs("title" % (option("-a") % "a", option("-b") % "b")) ==
              "title\n"
              "    -a  a\n"
              "    -b  b");
    }
    SECTION("group without documented members") {
        CHECK(docs((option("-n") & value("x")) % "text") == "-n <x>  text");
    }
    SECTION("only nested members have docstrings (issue 58)") {
        const auto cli = (option("--a") & value("A") % "help a",
                          option("-b") & value("B") % "help b") % "group 1";
        CHECK(docs(cli) ==
              "group 1\n"
              "    <A> help a\n"
              "    <B> help b");
    }
    SECTION("group with one parameter (issue 24)") {
        CHECK(docs(("group 1" % group(option("-a") % "a"),
                    "group 2" % (option("-b") % "b", option("-c") % "c"))) ==
              "group 1\n"
              "    -a  a\n"
              "\n"
              "group 2\n"
              "    -b  b\n"
              "    -c  c");
    }
}


//-------------------------------------------------------------------
TEST_CASE("documentation filter", "[documentation]")
{
    using namespace clipp;
    const auto fmt = doc_formatting{}.first_column(0).doc_column(4);

    const auto cli = (
        "options" % (option("-a") % "opt", option("-b").repeatable(true) % "rep"),
        "values" % (value("v") % "val", required("--req") % "req", option("-u"))
    );
    const auto text = [&](const param_filter& f) {
        return documentation(cli, fmt, f).str();
    };
    const auto has = [](const string& s, const char* part) {
        return s.find(part) != string::npos;
    };

    SECTION("default: only documented parameters") {
        CHECK(has(text(param_filter{}), "-a"));
        CHECK_FALSE(has(text(param_filter{}), "-u"));
    }
    SECTION("undocumented") {
        CHECK(text(param_filter{}.has_doc(tri::no)) == "values\n    -u");
    }
    SECTION("required") {
        const auto s = text(param_filter{}.required(tri::yes));
        CHECK((has(s, "<v>") && has(s, "--req")));
        //no empty groups
        CHECK_FALSE(has(s, "options"));
    }
    SECTION("positional") {
        const auto s = text(param_filter{}.blocking(tri::yes));
        CHECK((has(s, "<v>") && !has(s, "--req") && !has(s, "-a")));
    }
    SECTION("repeatable") {
        CHECK(text(param_filter{}.repeatable(tri::yes)) == "options\n    -b...\n    rep");
    }
    SECTION("prefix") {
        const auto s = text(param_filter{}.prefix("--"));
        CHECK((has(s, "--req") && !has(s, "-a")));
    }
}


//-------------------------------------------------------------------
TEST_CASE("man pages", "[documentation]")
{
    using namespace clipp;

    const auto cli = (option("-a") % "text", value("file"));
    auto fmt = doc_formatting{}.first_column(2).doc_column(6);
    auto man = make_man_page(cli, "exe", fmt);

    REQUIRE(man.size() == 2);
    CHECK(man[0].title() == "SYNOPSIS");
    CHECK(man[0].content() == "  exe [-a] <file>");

    man.prepend_section("DESCRIPTION", "  desc").append_section("LICENSE", "  MIT");

    std::ostringstream os;
    os << man;
    CHECK(os.str() ==
          "DESCRIPTION\n"
          "  desc\n"
          "\n"
          "SYNOPSIS\n"
          "  exe [-a] <file>\n"
          "\n"
          "OPTIONS\n"
          "  -a  text\n"
          "\n"
          "LICENSE\n"
          "  MIT\n");
}


//-------------------------------------------------------------------
TEST_CASE("debug output", "[debug]")
{
    using namespace clipp;

    const auto cli = (option("-a"), value("x"));
    std::ostringstream os;
    debug::print(os, cli);
    CHECK(os.str() == "(\n    [-a]\n    ~x\n)\n");

    os.str("");
    debug::print(os, parse({"-a", "-a", "1", "2"}, cli));
    CHECK(os.str() ==
          "#0 -a -> -a \t\n"
          "#1 -a -> -a \t[bad repeat 1]\n"
          "#2 1 -> x \t\n"
          "#3 2 -> x \t[bad repeat 1] [blocked]\n");
}
