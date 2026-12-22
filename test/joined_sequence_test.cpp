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
    active(int i_, char a_, char b_, char c_) : i{i_}, a{a_}, b{b_}, c{c_} {}

    active(int i_, const std::string& s_) : i{i_}, s{s_} {}

    int i = 0;
    char a = ' ', b = ' ', c = ' ';
    std::string s = "";

    friend bool operator == (const active& x, const active& y) noexcept {
        return (x.i == y.i &&
                x.a == y.a && x.b == y.b && x.c == y.c &&
                x.s == y.s);
    }

    friend std::ostream& operator << (std::ostream& os, const active& x) {
        return print_members(os, x.i, x.a, x.b, x.c, x.s);
    }
};


//-------------------------------------------------------------------
void test(std::initializer_list<const char*> args,
          const active& matches)
{
    using namespace clipp;

    auto one_char = [](const std::string& arg) {
        if(arg.empty() || !std::isalpha(arg[0])) return subrange{};
        return subrange{0,1};
    };

    active m;
    auto cli = group(
        option("-i").set(m.i,1) & value(one_char, "A", m.a),
        option("-j").set(m.i,2) & value(one_char, "A", m.a) & value(one_char, "B", m.b),
        option("-k").set(m.i,3) & value(one_char, "A", m.a) & value(one_char, "B", m.b) & value(one_char, "C", m.c)
        ,
        option("-m").set(m.i,4) & values(one_char, "char", [&](const std::string& a){m.s += a;})
        ,
        option("-o").set(m.i,9) & value("str", m.s)
    );

    run_wrapped_variants(args, cli,
              [&]{ m = active{}; },
              [&]{ CHECK(m == matches); });
}

} // namespace


//-------------------------------------------------------------------
TEST_CASE("flags joined with their values", "[joinable][values]")
{
    SECTION("separate arguments") {
        test({""}, active{});

        test({"-i"               }, active{1, ' ', ' ', ' '});
        test({"-i", "x"          }, active{1, 'x', ' ', ' '});
        test({"-i", "x", "y"     }, active{1, 'x', ' ', ' '});
        test({"-i", "x", "y", "z"}, active{1, 'x', ' ', ' '});

        test({"-j"               }, active{2, ' ', ' ', ' '});
        test({"-j", "x"          }, active{2, 'x', ' ', ' '});
        test({"-j", "x", "y"     }, active{2, 'x', 'y', ' '});
        test({"-j", "x", "y", "z"}, active{2, 'x', 'y', ' '});

        test({"-k"               }, active{3, ' ', ' ', ' '});
        test({"-k", "x"          }, active{3, 'x', ' ', ' '});
        test({"-k", "x", "y"     }, active{3, 'x', 'y', ' '});
        test({"-k", "x", "y", "z"}, active{3, 'x', 'y', 'z'});

        test({"-m"               }, active{4, ""});
        test({"-m", "x"          }, active{4, "x"});
        test({"-m", "x", "y"     }, active{4, "xy"});
        test({"-m", "x", "y", "z"}, active{4, "xyz"});

        test({"-o"               }, active{9, ""});
        test({"-o", "x"          }, active{9, "x"});
        test({"-o", "x", "y"     }, active{9, "x"});
        test({"-o", "x", "y", "z"}, active{9, "x"});
    }

    SECTION("flag and values in one argument") {
        test({"-i"   }, active{1, ' ', ' ', ' '});
        test({"-ix"  }, active{1, 'x', ' ', ' '});
        test({"-ixy" }, active{0, ' ', ' ', ' '});
        test({"-ixyz"}, active{0, ' ', ' ', ' '});

        test({"-j"   }, active{2, ' ', ' ', ' '});
        test({"-jx"  }, active{2, 'x', ' ', ' '});
        test({"-jxy" }, active{2, 'x', 'y', ' '});
        test({"-jxyz"}, active{0, ' ', ' ', ' '});

        test({"-k"    }, active{3, ' ', ' ', ' '});
        test({"-kx"   }, active{3, 'x', ' ', ' '});
        test({"-kxy"  }, active{3, 'x', 'y', ' '});
        test({"-kxyz" }, active{3, 'x', 'y', 'z'});
        test({"-kxyza"}, active{0, ' ', ' ', ' '});

        test({"-m"    }, active{4, ""});
        test({"-mx"   }, active{4, "x"});
        test({"-mxy"  }, active{4, "xy"});
        test({"-mxyz" }, active{4, "xyz"});
        test({"-mxyza"}, active{4, "xyza"});

        test({"-o"    }, active{9, ""});
        test({"-ox"   }, active{9, "x"});
        test({"-oxy"  }, active{9, "xy"});
        test({"-oxyz" }, active{9, "xyz"});
        test({"-oxyza"}, active{9, "xyza"});
    }
}
