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
struct active {
    active() = default;
    explicit
    active(const std::string f_,
           std::initializer_list<std::string> ts,
           bool http_, bool ftp_,
           std::initializer_list<std::string> ws) :
           http{http_}, ftp{ftp_}, f{f_}, tgts{ts}, wrong{ws}
    {}
    bool http = false, ftp = false;

    std::string f;
    std::vector<std::string> tgts;
    std::vector<std::string> wrong;

    friend bool operator == (const active& x, const active& y) noexcept {
        return x.http == y.http && x.ftp == y.ftp && x.f == y.f &&
               x.tgts == y.tgts &&
               x.wrong == y.wrong;
    }

    friend std::ostream& operator << (std::ostream& os, const active& x) {
        return print_members(os, x.http, x.ftp, x.f, x.tgts, x.wrong);
    }
};


//-------------------------------------------------------------------
void test(std::initializer_list<const char*> args,
          const active& matches)
{
    using namespace clipp;

    active m;

    auto cli = (
        value("file", m.f),
        required("-t") & values(match::prefix_not("-"), "target", m.tgts),
        option("--http").set(m.http) | option("--ftp").set(m.ftp),
        any_other(m.wrong)
    );

    run_wrapped_variants(args, cli,
              [&]{ m = active{}; },
              [&]{ CHECK(m == matches); });
}

} // namespace


//-------------------------------------------------------------------
TEST_CASE("positional value, repeatable value, alternatives and catch-all parameter", "[blocking][alternatives]")
{
    SECTION("valid arguments") {
        test({""}, active{});

        test({"abc"}, active{"abc", {}, false, false, {}});

        test({"abc", "--http"}, active{"abc", {}, true, false, {}});
        test({"abc", "--ftp"}, active{"abc", {}, false, true, {}});

        //conflicting options are not executed
        test({"abc", "--ftp", "--http"}, active{"abc", {}, false, false, {}});

        test({"abc", "-t", "--http"}, active{"abc", {}, true, false, {}});
        test({"abc", "-t", "--ftp"}, active{"abc", {}, false, true, {}});

        test({"abc", "-t", "tgt1", "--http"}, active{"abc", {"tgt1"}, true, false, {}});
        test({"abc", "-t", "tgt1", "--ftp"}, active{"abc", {"tgt1"}, false, true, {}});

        test({"abc", "-t", "tgt1", "t2", "--http"}, active{"abc", {"tgt1", "t2"}, true, false, {}});
        test({"abc", "-t", "tgt1", "t2", "--ftp"}, active{"abc", {"tgt1", "t2"}, false, true, {}});
    }

    SECTION("unknown arguments are caught by any_other") {
        test({"abc", "x"}, active{"abc", {}, false, false, {"x"}});
        test({"abc", "-x"}, active{"abc", {}, false, false, {"-x"}});
        test({"abc", "-ftp"}, active{"abc", {}, false, false, {"-ftp"}});
        test({"abc", "--ftpx"}, active{"abc", {}, false, false, {"--ftpx"}});

        test({"abc", "-x", "--http"}, active{"abc", {}, true, false, {"-x"}});
        test({"abc", "-x", "--ftp"}, active{"abc", {}, false, true, {"-x"}});
        test({"abc", "-x", "--ftp", "--http"}, active{"abc", {}, false, false, {"-x"}});

        test({"abc", "-t", "-x", "--http"}, active{"abc", {}, true, false, {"-x"}});
        test({"abc", "-t", "-x", "--ftp"}, active{"abc", {}, false, true, {"-x"}});

        test({"abc", "-t", "tgt1", "-x", "--http"}, active{"abc", {"tgt1"}, true, false, {"-x"}});
        test({"abc", "-t", "tgt1", "-x", "--ftp"}, active{"abc", {"tgt1"}, false, true, {"-x"}});

        test({"abc", "-t", "tgt1", "t2", "-x", "--http"}, active{"abc", {"tgt1", "t2"}, true, false, {"-x"}});
        test({"abc", "-t", "tgt1", "t2", "-x", "--ftp"}, active{"abc", {"tgt1", "t2"}, false, true, {"-x"}});
    }
}
