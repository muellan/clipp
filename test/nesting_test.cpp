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
class active {
public:
    active() { for(auto& x : b) x = false; }
    active(std::initializer_list<int> il) {
        if(il.size() != 17)
            throw std::logic_error{"test active not properly initialized"};

        auto i = il.begin();
        for(auto& x : b) {
            x = *i;
            ++i;
        }
    }

    bool& operator [] (int i)       noexcept { return b[i]; }
    bool  operator [] (int i) const noexcept { return b[i]; }

    friend bool operator == (const active& x, const active& y) noexcept {
        using std::begin; using std::end;
        return std::equal(begin(x.b), end(x.b), begin(y.b));
    }

    friend std::ostream& operator << (std::ostream& os, const active& res) {
        for(auto value : res.b) os << value;
        return os;
    }

private:
    bool b[17];
};


//-------------------------------------------------------------------
void test(std::initializer_list<const char*> args,
          const active& matches,
          const active& conflict = active{})
{
    using namespace clipp;

    active m;
    active c;

    auto cmd_a = command ("a"    ).set(m[ 0]).if_conflicted(set(c[ 0]));
    auto cmd_b = command ("b"    ).set(m[ 1]).if_conflicted(set(c[ 1]));
    auto cmd_c = command ("c"    ).set(m[ 2]).if_conflicted(set(c[ 2]));
    auto opt_d = option  ("-d"   ).set(m[ 3]).if_conflicted(set(c[ 3]));
    auto opt_e = option  ("-e"   ).set(m[ 4]).if_conflicted(set(c[ 4]));
    auto cmd_f = command ("f"    ).set(m[ 5]).if_conflicted(set(c[ 5]));
    auto opt_g = option  ("--gee").set(m[ 6]).if_conflicted(set(c[ 6]));
    auto cmd_h = command ("h"    ).set(m[ 7]).if_conflicted(set(c[ 7]));
    auto cmd_i = command ("i"    ).set(m[ 8]).if_conflicted(set(c[ 8]));
    auto cmd_j = command ("j"    ).set(m[ 9]).if_conflicted(set(c[ 9]));
    auto opt_k = option  ("k"    ).set(m[10]).if_conflicted(set(c[10]));
    auto cmd_l = command ("l"    ).set(m[11]).if_conflicted(set(c[11]));
    auto cmd_m = command ("m"    ).set(m[12]).if_conflicted(set(c[12]));
    auto req_n = required(">n"   ).set(m[13]).if_conflicted(set(c[13]));
    auto opt_o = option  ("-o"   ).set(m[14]).if_conflicted(set(c[14]));
    auto opt_x = option  ("-x"   ).set(m[15]).if_conflicted(set(c[15]));
    auto opt_y = option  ("y"    ).set(m[16]).if_conflicted(set(c[16]));

    auto cli = (
        cmd_a
        | ( (cmd_b | cmd_c), opt_d, opt_e)
        | ( cmd_f, opt_g)
        | ( cmd_h, ( cmd_i
                     | (cmd_j, opt_k)
                     | ((cmd_l | cmd_m), req_n, opt_o)
                   )
        ),
        opt_x, opt_y
    );

    run_wrapped_variants(args, cli,
              [&]{ m = active{}; c = active{}; },
              [&]{ CHECK(m == matches); CHECK(c == conflict); });
}

} // namespace


//-------------------------------------------------------------------
TEST_CASE("nested alternatives", "[alternatives][blocking]")
{
    test({""}, active{});

    test({"-x"},      active{0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,0});
    test({"y"},       active{0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1});
    test({"-x", "y"}, active{0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1});
    test({"y", "-x"}, active{0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1});

    test({"a"}, active{1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0});

    test({"b"},             active{0,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0});
    test({"b", "-d", "-e"}, active{0,1,0,1,1,0,0,0,0,0,0,0,0,0,0,0,0});
    test({"b", "-e", "-d"}, active{0,1,0,1,1,0,0,0,0,0,0,0,0,0,0,0,0});

    test({"c"},             active{0,0,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0});
    test({"c", "-d", "-e"}, active{0,0,1,1,1,0,0,0,0,0,0,0,0,0,0,0,0});
    test({"c", "-e", "-d"}, active{0,0,1,1,1,0,0,0,0,0,0,0,0,0,0,0,0});

    test({"f"},          active{0,0,0,0,0,1,0,0,0,0,0,0,0,0,0,0,0});
    test({"f", "--gee"}, active{0,0,0,0,0,1,1,0,0,0,0,0,0,0,0,0,0});

    test({"h"},                  active{0,0,0,0,0,0,0,1,0,0,0,0,0,0,0,0,0});
    test({"h", "i"},             active{0,0,0,0,0,0,0,1,1,0,0,0,0,0,0,0,0});

    test({"h", "j"},             active{0,0,0,0,0,0,0,1,0,1,0,0,0,0,0,0,0});
    test({"h", "j", "k"},        active{0,0,0,0,0,0,0,1,0,1,1,0,0,0,0,0,0});

    test({"h", "l"},             active{0,0,0,0,0,0,0,1,0,0,0,1,0,0,0,0,0});
    test({"h", "l", ">n"},       active{0,0,0,0,0,0,0,1,0,0,0,1,0,1,0,0,0});
    test({"h", "l", "-o", ">n"}, active{0,0,0,0,0,0,0,1,0,0,0,1,0,1,1,0,0});
    test({"h", "l", ">n", "-o"}, active{0,0,0,0,0,0,0,1,0,0,0,1,0,1,1,0,0});

    test({"h", "m"},             active{0,0,0,0,0,0,0,1,0,0,0,0,1,0,0,0,0});
    test({"h", "m", ">n"},       active{0,0,0,0,0,0,0,1,0,0,0,0,1,1,0,0,0});
    test({"h", "m", "-o", ">n"}, active{0,0,0,0,0,0,0,1,0,0,0,0,1,1,1,0,0});
    test({"h", "m", ">n", "-o"}, active{0,0,0,0,0,0,0,1,0,0,0,0,1,1,1,0,0});

    test({"a", "y", "-x"}, active{1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1});

    test({"b", "y", "-x"},             active{0,1,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1});
    test({"b", "-e", "-d", "y", "-x"}, active{0,1,0,1,1,0,0,0,0,0,0,0,0,0,0,1,1});
    test({"b", "-e", "-d", "-x", "y"}, active{0,1,0,1,1,0,0,0,0,0,0,0,0,0,0,1,1});

    test({"c", "y", "-x"},             active{0,0,1,0,0,0,0,0,0,0,0,0,0,0,0,1,1});
    test({"c", "-e", "-d", "y", "-x"}, active{0,0,1,1,1,0,0,0,0,0,0,0,0,0,0,1,1});
    test({"c", "-e", "-d", "-x", "y"}, active{0,0,1,1,1,0,0,0,0,0,0,0,0,0,0,1,1});

    test({"f", "y", "-x"},          active{0,0,0,0,0,1,0,0,0,0,0,0,0,0,0,1,1});
    test({"f", "--gee", "y", "-x"}, active{0,0,0,0,0,1,1,0,0,0,0,0,0,0,0,1,1});
    test({"f", "--gee", "-x", "y"}, active{0,0,0,0,0,1,1,0,0,0,0,0,0,0,0,1,1});

    test({"h"},                 active{0,0,0,0,0,0,0,1,0,0,0,0,0,0,0,0,0});
    test({"h", "i", "y", "-x"}, active{0,0,0,0,0,0,0,1,1,0,0,0,0,0,0,1,1});

    test({"h", "j"},                        active{0,0,0,0,0,0,0,1,0,1,0,0,0,0,0,0,0});
    test({"h", "j", "k", "y", "-x"},        active{0,0,0,0,0,0,0,1,0,1,1,0,0,0,0,1,1});
    test({"h", "j", "k", "-x", "y"},        active{0,0,0,0,0,0,0,1,0,1,1,0,0,0,0,1,1});

    test({"h", "l"},                        active{0,0,0,0,0,0,0,1,0,0,0,1,0,0,0,0,0});
    test({"h", "l", ">n"},                  active{0,0,0,0,0,0,0,1,0,0,0,1,0,1,0,0,0});
    test({"h", "l", ">n", "y", "-x"},       active{0,0,0,0,0,0,0,1,0,0,0,1,0,1,0,1,1});
    test({"h", "l", ">n", "-x", "y"},       active{0,0,0,0,0,0,0,1,0,0,0,1,0,1,0,1,1});
    test({"h", "l", ">n", "-x", "y"},       active{0,0,0,0,0,0,0,1,0,0,0,1,0,1,0,1,1});
    test({"h", "l", "-x", ">n", "y"},       active{0,0,0,0,0,0,0,1,0,0,0,1,0,0,0,1,1});
    test({"h", "l", "-x", "y", ">n"},       active{0,0,0,0,0,0,0,1,0,0,0,1,0,0,0,1,1});
    test({"h", "l", "y", "-x", ">n"},       active{0,0,0,0,0,0,0,1,0,0,0,1,0,0,0,1,1});
    test({"h", "l", "-o", ">n", "y", "-x"}, active{0,0,0,0,0,0,0,1,0,0,0,1,0,1,1,1,1});
    test({"h", "l", ">n", "-o", "y", "-x"}, active{0,0,0,0,0,0,0,1,0,0,0,1,0,1,1,1,1});
    test({"h", "l", "-o", ">n", "-x", "y"}, active{0,0,0,0,0,0,0,1,0,0,0,1,0,1,1,1,1});
    test({"h", "l", ">n", "-x", "-o", "y"}, active{0,0,0,0,0,0,0,1,0,0,0,1,0,1,0,1,1});
    test({"h", "l", "-x", "-o", ">n", "y"}, active{0,0,0,0,0,0,0,1,0,0,0,1,0,0,0,1,1});
    test({"h", "l", "-x", "y", ">n", "-o"}, active{0,0,0,0,0,0,0,1,0,0,0,1,0,0,0,1,1});
    test({"h", "l", "y", "-o", "-x", ">n"}, active{0,0,0,0,0,0,0,1,0,0,0,1,0,0,0,1,1});

    test({"h", "m"},                        active{0,0,0,0,0,0,0,1,0,0,0,0,1,0,0,0,0});
    test({"h", "m", ">n"},                  active{0,0,0,0,0,0,0,1,0,0,0,0,1,1,0,0,0});
    test({"h", "m", ">n", "y", "-x"},       active{0,0,0,0,0,0,0,1,0,0,0,0,1,1,0,1,1});
    test({"h", "m", ">n", "-x", "y"},       active{0,0,0,0,0,0,0,1,0,0,0,0,1,1,0,1,1});
    test({"h", "m", "-x", ">n", "y"},       active{0,0,0,0,0,0,0,1,0,0,0,0,1,0,0,1,1});
    test({"h", "m", ">n", "-x", "y"},       active{0,0,0,0,0,0,0,1,0,0,0,0,1,1,0,1,1});
    test({"h", "m", "-x", "y", ">n"},       active{0,0,0,0,0,0,0,1,0,0,0,0,1,0,0,1,1});
    test({"h", "m", "y", "-x", ">n"},       active{0,0,0,0,0,0,0,1,0,0,0,0,1,0,0,1,1});
    test({"h", "m", "-o", ">n", "y", "-x"}, active{0,0,0,0,0,0,0,1,0,0,0,0,1,1,1,1,1});
    test({"h", "m", ">n", "-o", "y", "-x"}, active{0,0,0,0,0,0,0,1,0,0,0,0,1,1,1,1,1});
    test({"h", "m", "-o", ">n", "-x", "y"}, active{0,0,0,0,0,0,0,1,0,0,0,0,1,1,1,1,1});
    test({"h", "m", "-x", "-o", ">n", "y"}, active{0,0,0,0,0,0,0,1,0,0,0,0,1,0,0,1,1});
    test({"h", "m", ">n", "-x", "-o", "y"}, active{0,0,0,0,0,0,0,1,0,0,0,0,1,1,0,1,1});
    test({"h", "m", "-x", "y", ">n", "-o"}, active{0,0,0,0,0,0,0,1,0,0,0,0,1,0,0,1,1});
    test({"h", "m", "y", "-o", "-x", ">n"}, active{0,0,0,0,0,0,0,1,0,0,0,0,1,0,0,1,1});
}
