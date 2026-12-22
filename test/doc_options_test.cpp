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

namespace {

std::string usage(const group& cli, doc_formatting fmt = doc_formatting{})
{
    return usage_lines(cli, "exe",
                       fmt.first_column(0).hide_optional_in_usage()).str();
}

std::string doc(const group& cli, bool hideDuplicates = true)
{
    return documentation(cli, doc_formatting{}.first_column(0).doc_column(10)
                              .hide_duplicates_in_doc(hideDuplicates)).str();
}

} // namespace


//-------------------------------------------------------------------
TEST_CASE("hide optional parameters in usage lines", "[usage]")
{
    const auto defaults = doc_formatting{};
    CHECK_FALSE(defaults.hide_optional_in_usage());
    const auto fmt = doc_formatting{}.hide_optional_in_usage();
    CHECK(fmt.hide_optional_in_usage());

    SECTION("simple interfaces") {
        CHECK(usage(( value("a"), option("-b") )) == "exe <a>");
        CHECK(usage(( option("-b"), value("a") )) == "exe <a>");
        CHECK(usage(( value("a"), option("-b") & value("x"), value("c") )) == "exe <a> <c>");
        CHECK(usage(( value("a"), option("-b") & opt_value("x"), opt_values("c") )) == "exe <a>");
        CHECK(usage(( required("-a") & value("x") & opt_value("y"), option("-b") )) == "exe -a <x>");
        CHECK(usage(( value("a"), values(2,"v"), repeatable(option("-l") & value("x")) ))
              == "exe <a> <v> <v>");
        CHECK(usage(( value("a"), joinable(option("-b"), option("-c")) )) == "exe <a>");
        CHECK(usage(( value("a"), joinable(option("-b"), required("-c")) )) == "exe <a> -c");
    }

    SECTION("alternatives") {
        CHECK(usage(( value("a"), option("-b") | option("-c") )) == "exe <a>");
        CHECK(usage(( value("a"), required("-b") | required("-c") )) == "exe <a> (-b|-c)");
        CHECK(usage(( command("a") | option("-h") )) == "exe (a|-h)");
        CHECK(usage(( ( command("a"), option("-x") ) | ( command("b"), option("-y") ) ))
              == "exe (a | b)");
    }

    SECTION("nothing left") {
        CHECK(usage(( option("-a"), option("-b") )) == "exe ");
        CHECK(usage(( option("-a") | option("-b") )) == "exe ");
        CHECK(usage(( option("-a") & value("b") )) == "exe ");
    }

    SECTION("several lines") {
        const auto common = ( option("-n") & value("name"), option("-h") );
        const auto cli = (
            required("-o") & value("path"),
            ( required("-z") & values("int") ) |
            ( required("--zrange") & value("min") & value("max") & opt_value("step") ),
            common
        );
        CHECK(usage(cli) ==
              "exe -o <path> -z <int>...\nexe -o <path> --zrange <min> <max>");

        const auto cmds = (
            ( command("make"), value("in"), option("-a"), option("-b") ) |
            ( command("find"), values("in"), option("-c"), option("-d") ) |
            ( option("-x"), option("-y"), option("-z") )
        );
        CHECK(usage(cmds) == "exe make <in>\nexe find <in>...");
    }

    SECTION("labels in documentation are not affected") {
        CHECK(documentation(group{(option("-a") & opt_value("x")) % "text"},
                            doc_formatting{fmt}.first_column(0).doc_column(10)).str()
              == "-a <x>    text");
    }
}



//-------------------------------------------------------------------
TEST_CASE("hide duplicates in documentation", "[documentation]")
{
    const auto defaults = doc_formatting{};
    CHECK_FALSE(defaults.hide_duplicates_in_doc());
    const auto fmt = doc_formatting{}.hide_duplicates_in_doc();
    CHECK(fmt.hide_duplicates_in_doc());

    SECTION("re-used options") {
        const auto arg1 = required("--arg1") % "doc 1";
        const auto arg2 = required("--arg2") % "doc 2";
        const auto arg3 = required("--arg3") % "doc 3";
        const auto cli = ( ( command("cmd1"), arg1, arg2 ) |
                           ( command("cmd2"), arg2, arg3 ) |
                           ( command("cmd3"), arg1, arg3 ) );

        CHECK(doc(cli) == "--arg1    doc 1\n--arg2    doc 2\n--arg3    doc 3");
        CHECK(doc(cli,false) == "--arg1    doc 1\n--arg2    doc 2\n"
                                "--arg2    doc 2\n--arg3    doc 3\n"
                                "--arg1    doc 1\n--arg3    doc 3");
        //usage lines still contain all parameters
        CHECK(usage_lines(cli, "exe", doc_formatting{}.first_column(0)
                          .hide_duplicates_in_doc()).str() ==
              "exe cmd1 --arg1 --arg2\nexe cmd2 --arg2 --arg3\nexe cmd3 --arg1 --arg3");
    }

    SECTION("same flags, different text") {
        CHECK(doc(( option("-a") % "one", option("-a") % "two" ))
              == "-a        one\n-a        two");
    }

    SECTION("same text, different flags") {
        CHECK(doc(( option("-a") % "one", option("-a", "-b") % "one" ))
              == "-a        one\n-a, -b    one");
    }

    SECTION("documented options with values") {
        const auto opt = ( option("-n") & value("x") ) % "count";
        CHECK(doc(( ( command("a"), opt ) | ( command("b"), opt ) ))
              == "-n <x>    count");
    }

    SECTION("titled groups without any new entries are left out") {
        const auto common = "common:" % ( option("-a") % "one", option("-b") % "two" );
        CHECK(doc(( ( command("x"), common ) | ( command("y"), common ) ))
              == "common:\n    -a    one\n    -b    two");
    }

    SECTION("titled groups with new entries") {
        const auto a = option("-a") % "one";
        CHECK(doc(( "first:"  % ( a, option("-b") % "two" ),
                    "second:" % ( a, option("-c") % "three" ) ))
              == "first:\n    -a    one\n    -b    two\n\nsecond:\n    -c    three");
    }
}
