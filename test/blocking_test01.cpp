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
    active(bool a_, bool b_, bool c_, bool d_, bool e_, bool f_, int i_ = 0) :
        a{a_}, b{b_}, c{c_}, d{d_}, e{e_}, f{f_}, i{i_}
    {}
    bool a = false, b = false, c = false, d = false, e = false, f = false;
    int i = 0;

    friend bool operator == (const active& x, const active& y) noexcept {
        return (x.a == y.a && x.b == y.b && x.c == y.c && x.d == y.d &&
                x.e == y.e && x.f == y.f && x.i == y.i);
    }

    friend std::ostream& operator << (std::ostream& os, const active& x) {
        return print_members(os, x.a, x.b, x.c, x.d, x.e, x.f, x.i);
    }
};


//-------------------------------------------------------------------
void test(std::initializer_list<const char*> args,
          const active& matches)
{
    using namespace clipp;

    active m;

    auto cli = (
        option("-a").set(m.a),

        command("-b").set(m.b),
        option("-c").set(m.c),
        option("-i") & value("i", m.i),
        option("-d").set(m.d),

        command("-e").set(m.e),
        option("-f").set(m.f)
    );

    run_test(args, cli, [&]{ CHECK(m == matches); });
}

} // namespace


//-------------------------------------------------------------------
TEST_CASE("commands separate scopes of non-positional options", "[blocking]")
{
    test({""}, active{});

    test({"-a"}, active{1,0,0,0,0,0, 0});

    test({"-a", "-c"}, active{1,0,0,0,0,0, 0});
    test({"-a", "-d"}, active{1,0,0,0,0,0, 0});
    test({"-a", "-e"}, active{1,0,0,0,0,0, 0});
    test({"-a", "-f"}, active{1,0,0,0,0,0, 0});
    test({"-a", "-i", "123"}, active{1,0,0,0,0,0, 0});

    test({"-b"}, active{0,1,0,0,0,0, 0});
    test({"-b", "-a"}, active{0,1,0,0,0,0, 0});
    test({"-a", "-b"}, active{1,1,0,0,0,0, 0});

    test({"-b", "-c"}, active{0,1,1,0,0,0, 0});
    test({"-a", "-b", "-c"}, active{1,1,1,0,0,0, 0});
    test({"-a", "-b", "-c", "-i"}, active{1,1,1,0,0,0, 0});
    test({"-a", "-b", "-c", "-i", "123"}, active{1,1,1,0,0,0, 123});

    test({"-b", "-i", "123"},             active{0,1,0,0,0,0, 123});
    test({"-a", "-b", "-i", "123"},       active{1,1,0,0,0,0, 123});
    test({"-a", "-b", "-c", "-i", "123"}, active{1,1,1,0,0,0, 123});
    test({"-a", "-b", "-d", "-i", "123"}, active{1,1,0,1,0,0, 123});
    test({"-a", "-b", "-i", "123", "-c"}, active{1,1,1,0,0,0, 123});
    test({"-a", "-b", "-i", "123", "-d"}, active{1,1,0,1,0,0, 123});

    test({"-b", "-i", "123", "-a"}, active{0,1,0,0,0,0, 123});
    test({"-b", "-i", "123", "-a"}, active{0,1,0,0,0,0, 123});

    test({"-b", "-i", "123", "-d", "-c"}, active{0,1,1,1,0,0, 123});
    test({"-b", "-i", "123", "-c", "-d"}, active{0,1,1,1,0,0, 123});
    test({"-b", "-c", "-i", "123", "-d"}, active{0,1,1,1,0,0, 123});
    test({"-b", "-c", "-d", "-i", "123"}, active{0,1,1,1,0,0, 123});
    test({"-b", "-d", "-c", "-i", "123"}, active{0,1,1,1,0,0, 123});
    test({"-b", "-d", "-i", "123", "-c"}, active{0,1,1,1,0,0, 123});

    test({"-a", "-b", "-i", "123", "-d", "-c"}, active{1,1,1,1,0,0, 123});
    test({"-a", "-b", "-i", "123", "-c", "-d"}, active{1,1,1,1,0,0, 123});
    test({"-a", "-b", "-c", "-i", "123", "-d"}, active{1,1,1,1,0,0, 123});
    test({"-a", "-b", "-c", "-d", "-i", "123"}, active{1,1,1,1,0,0, 123});
    test({"-a", "-b", "-d", "-c", "-i", "123"}, active{1,1,1,1,0,0, 123});
    test({"-a", "-b", "-d", "-i", "123", "-c"}, active{1,1,1,1,0,0, 123});

    test({"-b", "-c", "-d"},             active{0,1,1,1,0,0, 0});
    test({"-b", "-c", "-d", "-e"},       active{0,1,1,1,1,0, 0});
    test({"-b", "-c", "-d", "-e", "-f"}, active{0,1,1,1,1,1, 0});

    test({"-a", "-b", "-c", "-d"},             active{1,1,1,1,0,0, 0});
    test({"-a", "-b", "-c", "-d", "-e"},       active{1,1,1,1,1,0, 0});
    test({"-a", "-b", "-c", "-d", "-e", "-f"}, active{1,1,1,1,1,1, 0});

    test({"-b", "-f"},       active{0,1,0,0,0,0, 0});
    test({"-b", "-e", "-f"}, active{0,1,0,0,1,1, 0});

    test({"-a", "-b", "-f"},       active{1,1,0,0,0,0, 0});
    test({"-a", "-b", "-e", "-f"}, active{1,1,0,0,1,1, 0});

    test({"-b", "-e", "-c"},        active{0,1,0,0,1,0, 0});
    test({"-b", "-e", "-d"},        active{0,1,0,0,1,0, 0});
    test({"-b", "-e", "-i", "123"}, active{0,1,0,0,1,0, 0});

    test({"-a", "-b", "-e", "-c"},        active{1,1,0,0,1,0, 0});
    test({"-a", "-b", "-e", "-d"},        active{1,1,0,0,1,0, 0});
    test({"-a", "-b", "-e", "-i", "123"}, active{1,1,0,0,1,0, 0});
}
