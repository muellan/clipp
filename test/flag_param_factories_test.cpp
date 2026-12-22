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

//-------------------------------------------------------------------
template<class... Strings>
void test_param_init(std::initializer_list<const char*> expected,
                     Strings&&... init)
{
    using namespace clipp;

    auto p = parameter{std::forward<Strings>(init)...};

    CHECK(p.flags() == arg_list(begin(expected), end(expected)));
}

} // namespace


//-------------------------------------------------------------------
TEST_CASE("parameter factories accept all combinations of string types", "[flags]")
{
    using namespace clipp;

    arg_string a ("-a");
    arg_string b ("-b");
    arg_string c ("-c");

    auto cli = (
        option("-a", "-b", "-c"),
        option(a, "-b", "-c"),
        option("-a", b, "-c"),
        option("-a", "-b", c),
        option(a, b, "-c"),
        option(a, "-b", c),
        option("-a", b, c),
        option(a, b, c)
        ,
        required("-a", "-b", "-c"),
        required(a, "-b", "-c"),
        required("-a", b, "-c"),
        required("-a", "-b", c),
        required(a, b, "-c"),
        required(a, "-b", c),
        required("-a", b, c),
        required(a, b, c)
        ,
        command("-a", "-b", "-c"),
        command(a, "-b", "-c"),
        command("-a", b, "-c"),
        command("-a", "-b", c),
        command(a, b, "-c"),
        command(a, "-b", c),
        command("-a", b, c),
        command(a, b, c)
    );

    CHECK(cli.size() == 24);
    CHECK(cli.all_flags().size() == 3 * 24);
}


//-------------------------------------------------------------------
TEST_CASE("parameter construction from flags", "[flags]")
{
    using clipp::arg_string;
    using clipp::arg_list;

    SECTION("one letter flags") {
        test_param_init({"a"}, "a");
        test_param_init({"a", "b"}, "a", "b");
        test_param_init({"a", "b", "c"}, "a", "b", "c");
        test_param_init({"a", "b", "c", "d"}, "a", "b", "c", "d");
    }

    SECTION("mixed string types") {
        test_param_init({"a"}, arg_string("a"));
        test_param_init({"a", "b"}, arg_string("a"), "b");
        test_param_init({"a", "b"}, "a", arg_string("b"));
        test_param_init({"a", "b", "c"}, "a", arg_string("b"), "c");
    }

    SECTION("lists of flags") {
        test_param_init({"a"}, arg_list{"a"});
        test_param_init({"a", "b"}, arg_list{"a", "b"});
        test_param_init({"a", "b", "c"}, arg_list{"a", "b", "c"});
        test_param_init({"a", "b", "c", "d"}, arg_list{"a", "b", "c", "d"});
    }

    SECTION("multi-letter flags") {
        test_param_init({"-a"}, "-a");
        test_param_init({"-a", "-b"}, "-a", "-b");
        test_param_init({"-a", "-b", "-c"}, "-a", "-b", "-c");
        test_param_init({"-a", "-b", "-c", "-d"}, "-a", "-b", "-c", "-d");

        test_param_init({"a", "-b"}, "a", "-b");
        test_param_init({"a", "-b", "c"}, "a", "-b", "c");
        test_param_init({"a", "-b", "c", "d"}, "a", "-b", "c", "d");

        test_param_init({"--aa"}, "--aa");
        test_param_init({"--aa", "--bb-ee"}, "--aa", "--bb-ee");
        test_param_init({"--aa", "--bb-ee", "cee"}, "--aa", "--bb-ee", "cee");
    }

    SECTION("empty flags are removed") {
        test_param_init({}, "");
        test_param_init({"a"}, "a", "");
        test_param_init({"a"}, "", "a");
        test_param_init({"a"}, "", "a", "");

        test_param_init({"a", "b"}, "", "a", "b");
        test_param_init({"a", "b"}, "a", "", "b");
        test_param_init({"a", "b"}, "a", "b", "");

        test_param_init({"a", "b", "c"}, "", "a", "b", "c");
        test_param_init({"a", "b", "c"}, "a", "", "b", "c");
        test_param_init({"a", "b", "c"}, "a", "b", "", "c");
        test_param_init({"a", "b", "c"}, "a", "b", "c", "");
    }

    SECTION("spaces in flags are removed") {
        test_param_init({"a", "b"}, " ", "a", "b");
        test_param_init({"a", "b"}, "a", " ", "b");
        test_param_init({"a", "b"}, "a", "b", " ");

        test_param_init({"a", "b"}, "  ", "a", "b");
        test_param_init({"a", "b"}, "a", "  ", "b");
        test_param_init({"a", "b"}, "a", "b", "  ");

        test_param_init({"-a"}, "- a");
        test_param_init({"-a", "-b"}, "-a", "- b");
        test_param_init({"-a", "-b", "-c"}, "-a", "- b", "-c");
        test_param_init({"-a", "-b", "-c", "-d"}, "-a", "-b", "- c", "-d");

        test_param_init({"-a"}, " -  a");
        test_param_init({"-a", "-b"}, "- a ", "   -   b");
        test_param_init({"-a", "-b", "-c"}, "-a", "-   b", " -   c");
        test_param_init({"-a", "-b", "-c", "-d"}, "-  a    ", "-    b", "  - c", "-d");
    }
}
