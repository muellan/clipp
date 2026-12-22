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
    active(bool o_, std::string ov_ = "_", std::string pv_ = "_"):
        o{o_}, ov{std::move(ov_)}, pv{std::move(pv_)}
    {}

    bool o = false;
    std::string ov = "_";
    std::string pv = "_";

    friend bool operator == (const active& x, const active& y) noexcept {
        return (x.o == y.o && x.ov == y.ov && x.pv == y.pv);
    }

    friend std::ostream& operator << (std::ostream& os, const active& x) {
        return print_members(os, x.o, x.ov, x.pv);
    }
};


//-------------------------------------------------------------------
void test_empty(std::initializer_list<const char*> args,
                const active& matches)
{
    using namespace clipp;

    active m;
    auto cli = (
      option("-o", "--opt").set(m.o) & value(match::any, "O", m.ov),
      value("P", m.pv)
    );

    run_wrapped_variants(args, cli,
              [&]{ m = active{}; },
              [&]{ CHECK(m == matches); });

}


//-------------------------------------------------------------------
void test_nonempty(std::initializer_list<const char*> args,
                   const active& matches)
{
    using namespace clipp;

    active m;
    auto cli = (
      option("-o", "--opt").set(m.o) & value(match::nonempty, "O", m.ov),
      value("P", m.pv)
    );

    run_wrapped_variants(args, cli,
              [&]{ m = active{}; },
              [&]{ CHECK(m == matches); });

}

} // namespace


//-------------------------------------------------------------------
TEST_CASE("empty arguments", "[values]")
{
    test_empty({}, active{});
    test_empty({""}, active{});
    test_empty({"-o"}, active{true});
    test_empty({"-o", ""}, active{true, ""});
    test_empty({"-o", "X"}, active{true, "X"});
    test_empty({"X"}, active{false, "_", "X"});
    test_empty({"-o", "", "X"}, active{true, "", "X"});

    test_nonempty({}, active{});
    test_nonempty({""}, active{});
    test_nonempty({"-o"}, active{true});
    test_nonempty({"-o", ""}, active{true});
    test_nonempty({"-o", "X"}, active{true, "X"});
    test_nonempty({"X"}, active{false, "_", "X"});

    //ambiguous -> cannot map to value "P", expects value "O" first
    test_nonempty({"-o", "", "X"}, active{true});
}
