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

clipp::arg_list flags(const clipp::parameter& p) { return p.flags(); }

using list = clipp::arg_list;

} // namespace


//-------------------------------------------------------------------
TEST_CASE("prefixes and suffixes of single parameters", "[flags]")
{
    using namespace clipp;

    CHECK(flags(with_prefix("-", option("a", "-b"))) == (list{"-a", "-b"}));
    CHECK(flags(with_prefixes_short_long("-", "--", option("a", "all"))) == (list{"-a", "--all"}));
    CHECK(flags(with_suffix("=", option("a", "b="))) == (list{"a=", "b="}));
    CHECK(flags(with_suffixes_short_long(":", ":=", option("a", "all"))) == (list{"a:", "all:="}));

    SECTION("suffix that also occurs elsewhere") {
        CHECK(flags(with_suffix("=", option("a=b="))) == (list{"a=b="}));
        CHECK(flags(with_suffix("=", option("a=b"))) == (list{"a=b="}));
        CHECK(flags(with_suffixes_short_long(":", "ab", option("abcab"))) == (list{"abcab"}));
    }
    SECTION("nothing to add") {
        CHECK(flags(with_prefix("", option("a"))) == (list{"a"}));
        CHECK(flags(with_suffix("", option("a"))) == (list{"a"}));
        CHECK(flags(with_prefix("-", value("x"))).empty());
    }
}


//-------------------------------------------------------------------
TEST_CASE("prefixes and suffixes of groups", "[flags]")
{
    using namespace clipp;
    int x = 0;

    CHECK(with_prefix("-", option("a"), option("b") & value("x",x)).all_flags()
          == (list{"-a", "-b"}));
    CHECK(with_prefixes_short_long("-", "--", option("a", "all"), (option("b"), option("cd"))).all_flags()
          == (list{"-a", "--all", "-b", "--cd"}));
    CHECK(with_suffix("=", option("a") & value("x",x), option("b")).all_flags()
          == (list{"a=", "b="}));
    CHECK(with_suffixes_short_long(":", ":=", option("a", "all"), option("b")).all_flags()
          == (list{"a:", "all:=", "b:"}));

    auto cli = with_suffix("=", option("a") & value("x",x), option("b"));
    CHECK(bool(parse({"a=5"}, cli)));
    CHECK(x == 5);
}


//-------------------------------------------------------------------
TEST_CASE("flag strings", "[flags]")
{
    using namespace clipp;

    //whitespace is removed, empty flags are ignored
    CHECK(flags(option(" -a ", "", "- b")) == (list{"-a", "-b"}));
    CHECK(flags(option("")).empty());
    CHECK_FALSE(option("-a").match(""));
    CHECK(option("-a", "-ab").match("-abc").length() == 3);

    const auto g = (option("-a", "--all"), option("-b"));
    CHECK(g.common_flag_prefix() == "-");
    CHECK(g.flags_are_prefix_free());
    CHECK_FALSE((option("-a"), option("-ab")).flags_are_prefix_free());
}
