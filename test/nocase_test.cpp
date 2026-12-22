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


//-------------------------------------------------------------------
TEST_CASE("case-insensitive flags", "[flags][nocase]")
{
    SECTION("setter and getter") {
        CHECK_FALSE(option("-abcd").nocase());
        CHECK(option("-abcd").nocase(true).nocase());
        CHECK_FALSE(option("-abcd").nocase(true).nocase(false).nocase());
        CHECK_FALSE(value("x").nocase());
        CHECK(option("-aBc").nocase(true).flags().front() == "-aBc");
    }

    SECTION("options") {
        bool found = false;
        for(const char* flag : {"-abcd", "-AbCd", "-ABCD", "--Long", "--LONG"}) {
            CAPTURE(flag);
            found = false;
            CHECK(bool(parse({flag}, group{option("-abcd","--long").nocase(true).set(found)})));
            CHECK(found);
        }
        found = false;
        CHECK_FALSE(bool(parse({"-ABCD"}, group{option("-abcd").set(found)})));
        CHECK_FALSE(bool(parse({"-ABCD"}, group{option("-abcd").nocase(false).set(found)})));
        CHECK_FALSE(bool(parse({"-ABC"}, group{option("-abcd").nocase(true).set(found)})));
        CHECK_FALSE(bool(parse({"-ABCDE"}, group{option("-abcd").nocase(true).set(found)})));
        CHECK_FALSE(found);
    }

    SECTION("commands, required flags and values") {
        std::string s, a;
        const auto cli = ( command("Make").nocase(true).set(a),
                           required("-f").nocase(true) & value("file", s).nocase(true) );
        CHECK(bool(parse({"mAKE", "-F", "FiLe"}, cli)));
        CHECK(a == "mAKE");
        CHECK(s == "FiLe");
        CHECK_FALSE(bool(parse({"mAKE", "-x", "FiLe"}, cli)));
    }

    SECTION("only ASCII letters") {
        CHECK_FALSE(bool(parse({"-\xC3\x84"}, group{option("-\xC3\xA4").nocase(true)})));
        CHECK(bool(parse({"-\xC3\xA4""A"}, group{option("-\xC3\xA4""a").nocase(true)})));
        CHECK_FALSE(bool(parse({"{"}, group{option("[").nocase(true)})));
        CHECK_FALSE(bool(parse({"@"}, group{option("`").nocase(true)})));
    }

    SECTION("flags joined with values") {
        int n = 0;
        double x = 0;
        const auto cli = ( option("-n").nocase(true) & value("n", n),
                           option("-x=").nocase(true) & value("x", x) );
        CHECK(bool(parse({"-N12", "-X=2.5"}, cli)));
        CHECK(n == 12);
        CHECK(x == 2.5);
        //leading digits belong to the flag's value
        CHECK(bool(parse({"-X=1", ".5"}, cli)));
        CHECK(x == 1.5);
    }

    SECTION("joinable flags") {
        int a = 0, b = 0;
        auto cli = joinable( option("--xA0").nocase(true)([&]{ ++a; }),
                             option("--xB1").nocase(true)([&]{ ++b; }) );
        for(const char* arg : {"--xA0B1", "--xa0b1", "--XB1A0", "--XA0--XB1"}) {
            CAPTURE(arg);
            a = b = 0;
            CHECK(bool(parse({arg}, cli)));
            CHECK(a == 1);
            CHECK(b == 1);
        }
        cli = joinable( option("-a").nocase(true), option("-b") );
        CHECK(bool(parse({"-Ab"}, cli)));
        CHECK_FALSE(bool(parse({"-aB"}, cli)));
    }

    SECTION("case-sensitive and case-insensitive flags in one interface") {
        bool v = false, w = false;
        const auto cli = ( option("-v").nocase(true).set(v), option("-w").set(w) );
        CHECK(bool(parse({"-V", "-w"}, cli)));
        CHECK(v);
        CHECK(w);
        CHECK_FALSE(bool(parse({"-W"}, cli)));
    }

    SECTION("prefix check") {
        CHECK((option("-a"), option("-AB")).flags_are_prefix_free());
        CHECK_FALSE((option("-a").nocase(true), option("-AB")).flags_are_prefix_free());
        CHECK_FALSE((option("-a"), option("-AB").nocase(true)).flags_are_prefix_free());
        CHECK((option("-a").nocase(true), option("-A")).flags_are_prefix_free());
    }

    SECTION("for an entire interface") {
        auto cli = ( option("-a"), ( option("-b") & value("x") ) );
        for_all_params(cli, [](parameter& p) { p.nocase(true); });
        CHECK(bool(parse({"-B", "1", "-A"}, cli)));
    }

    SECTION("documentation shows flags as they were defined") {
        CHECK(usage_lines(group{option("-aB").nocase(true)}, "exe").str()
              == "        exe [-aB]");
    }
}
