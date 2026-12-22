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
    active(bool a_,
           bool ie_, bool je_, bool ke_, bool ve_,
           int i_, int j_, int k_, std::initializer_list<int> v_)
    :
        a{a_},
        ie{ie_}, je{je_}, ke{ke_}, ve{ve_},
        i{i_}, j{j_}, k{k_}, v{v_}
    {}

    //option presence
    bool a = false;
    //requirement error
    bool ie = false, je = false, ke = false, ve = false;
    //values
    int i = 0, j = 0, k = 0;
    std::vector<int> v;

    friend bool operator == (const active& x, const active& y) noexcept {
        return (x.a == y.a && x.ie == y.ie && x.je == y.je &&
                x.ke == y.ke && x.ve == y.ve && x.i == y.i &&
                x.j == y.j && x.k == y.k &&
                x.v == y.v);
    }

    friend std::ostream& operator << (std::ostream& os, const active& x) {
        return print_members(os, x.a, x.ie, x.je, x.ke, x.ve, x.i, x.j, x.k,
                             x.v);
    }
};


//-------------------------------------------------------------------
void test(std::initializer_list<const char*> args,
          const active& matches)
{
    using namespace clipp;

    active m;

    auto cli = group(
        option("-a").set(m.a) & opt_value("i", m.i).if_missing(set(m.ie))
        ,
        option("-b").set(m.a) & opt_value("i", m.i).if_missing(set(m.ie))
                              & opt_value("j", m.j).if_missing(set(m.je))
        ,
        option("-c").set(m.a) & opt_value("i", m.i).if_missing(set(m.ie))
                              & opt_value("j", m.j).if_missing(set(m.je))
                              & opt_value("k", m.k).if_missing(set(m.ke))
        ,
        option("-d").set(m.a) & opt_values("v", m.v).if_missing(set(m.ve))
        ,
        option("-e").set(m.a) & opt_value("i", m.i).if_missing(set(m.ie))
                              & opt_values("v", m.v).if_missing(set(m.ve))
        ,
        option("-f").set(m.a) & opt_value("i", m.i).if_missing(set(m.ie))
                              & opt_value("j", m.j).if_missing(set(m.je))
                              & opt_values("v", m.v)
        ,
        option("-k").set(m.a) & value("i", m.i).if_missing(set(m.ie))
        ,
        option("-l").set(m.a) & value("i", m.i).if_missing(set(m.ie))
                              & opt_value("j", m.j).if_missing(set(m.je))
        ,
        option("-m").set(m.a) & value("i", m.i).if_missing(set(m.ie))
                              & opt_value("j", m.j).if_missing(set(m.je))
                              & opt_value("k", m.k)
        ,
        option("-n").set(m.a) & values("v", m.v).if_missing(set(m.ve))
        ,
        option("-o").set(m.a) & value("i", m.i).if_missing(set(m.ie))
                              & opt_values("v", m.v).if_missing(set(m.ve))
        ,
        option("-p").set(m.a) & value("i", m.i).if_missing(set(m.ie))
                              & value("j", m.j).if_missing(set(m.je))
                              & opt_values("v", m.v).if_missing(set(m.ve))
        ,
        option("-q").set(m.a) & value("i", m.i).if_missing(set(m.ie))
                              & value("j", m.j).if_missing(set(m.je))
                              & values("v", m.v).if_missing(set(m.ve))
        ,
        option("-r").set(m.a) & value("i", m.i).if_missing(set(m.ie))
                              & value("j", m.j).if_missing(set(m.je))
        ,
        option("-s").set(m.a) & value("i", m.i).if_missing(set(m.ie))
                              & value("j", m.j).if_missing(set(m.je))
                              & opt_value("k", m.k).if_missing(set(m.ke))
        ,
        option("-t").set(m.a) & value("i", m.i).if_missing(set(m.ie))
                              & value("j", m.j).if_missing(set(m.je))
                              & value("k", m.k).if_missing(set(m.ke))
    );

    run_wrapped_variants(args, cli,
              [&]{ m = active{}; },
              [&]{ CHECK(m == matches); });
}

} // namespace


//-------------------------------------------------------------------
TEST_CASE("options with sequences of required, optional and repeatable values", "[values][required]")
{
    test({""},   active{});

    test({"-a"},      active{1, 0,0,0,0, 0,0,0,{}});
    test({"-a", "2"}, active{1, 0,0,0,0, 2,0,0,{}});

    test({"-b"},           active{1, 0,0,0,0, 0,0,0,{}});
    test({"-b", "2"},      active{1, 0,0,0,0, 2,0,0,{}});
    test({"-b", "2", "3"}, active{1, 0,0,0,0, 2,3,0,{}});

    test({"-c"},                active{1, 0,0,0,0, 0,0,0,{}});
    test({"-c", "2"},           active{1, 0,0,0,0, 2,0,0,{}});
    test({"-c", "2", "3" },     active{1, 0,0,0,0, 2,3,0,{}});
    test({"-c", "2", "3", "4"}, active{1, 0,0,0,0, 2,3,4,{}});

    test({"-d"},                     active{1, 0,0,0,0, 0,0,0,{}});
    test({"-d", "2"},                active{1, 0,0,0,0, 0,0,0,{2}});
    test({"-d", "2", "3"},           active{1, 0,0,0,0, 0,0,0,{2,3}});
    test({"-d", "2", "3", "4"},      active{1, 0,0,0,0, 0,0,0,{2,3,4}});
    test({"-d", "2", "3", "4", "5"}, active{1, 0,0,0,0, 0,0,0,{2,3,4, 5}});

    test({"-c", "2", "-d", "3"}, active{1, 0,0,0,0, 2,0,0,{3}});
    test({"-d", "3", "-c", "2"}, active{1, 0,0,0,0, 2,0,0,{3}});

    test({"-e"},                     active{1, 0,0,0,0, 0,0,0,{}});
    test({"-e", "2"},                active{1, 0,0,0,0, 2,0,0,{}});
    test({"-e", "2", "3"},           active{1, 0,0,0,0, 2,0,0,{3}});
    test({"-e", "2", "3", "4"},      active{1, 0,0,0,0, 2,0,0,{3,4}});
    test({"-e", "2", "3", "4", "5"}, active{1, 0,0,0,0, 2,0,0,{3,4, 5}});

    test({"-f"},                     active{1, 0,0,0,0, 0,0,0,{}});
    test({"-f", "2"},                active{1, 0,0,0,0, 2,0,0,{}});
    test({"-f", "2", "3"},           active{1, 0,0,0,0, 2,3,0,{}});
    test({"-f", "2", "3", "4"},      active{1, 0,0,0,0, 2,3,0,{4}});
    test({"-f", "2", "3", "4", "5"}, active{1, 0,0,0,0, 2,3,0,{4, 5}});

    test({"-k"},      active{1, 1,0,0,0, 0,0,0,{}});
    test({"-k", "2"}, active{1, 0,0,0,0, 2,0,0,{}});

    test({"-l"},           active{1, 1,0,0,0, 0,0,0,{}});
    test({"-l", "2"},      active{1, 0,0,0,0, 2,0,0,{}});
    test({"-l", "2", "3"}, active{1, 0,0,0,0, 2,3,0,{}});

    test({"-m"},                active{1, 1,0,0,0, 0,0,0,{}});
    test({"-m", "2"},           active{1, 0,0,0,0, 2,0,0,{}});
    test({"-m", "2", "3" },     active{1, 0,0,0,0, 2,3,0,{}});
    test({"-m", "2", "3", "4"}, active{1, 0,0,0,0, 2,3,4,{}});

    test({"-n"},                     active{1, 0,0,0,1, 0,0,0,{}});
    test({"-n", "2"},                active{1, 0,0,0,0, 0,0,0,{2}});
    test({"-n", "2", "3"},           active{1, 0,0,0,0, 0,0,0,{2,3}});
    test({"-n", "2", "3", "4"},      active{1, 0,0,0,0, 0,0,0,{2,3,4}});
    test({"-n", "2", "3", "4", "5"}, active{1, 0,0,0,0, 0,0,0,{2,3,4, 5}});

    test({"-o"},                     active{1, 1,0,0,0, 0,0,0,{}});
    test({"-o", "2"},                active{1, 0,0,0,0, 2,0,0,{}});
    test({"-o", "2", "3"},           active{1, 0,0,0,0, 2,0,0,{3}});
    test({"-o", "2", "3", "4"},      active{1, 0,0,0,0, 2,0,0,{3,4}});
    test({"-o", "2", "3", "4", "5"}, active{1, 0,0,0,0, 2,0,0,{3,4, 5}});

    test({"-p"},                     active{1, 1,1,0,0, 0,0,0,{}});
    test({"-p", "2"},                active{1, 0,1,0,0, 2,0,0,{}});
    test({"-p", "2", "3"},           active{1, 0,0,0,0, 2,3,0,{}});
    test({"-p", "2", "3", "4"},      active{1, 0,0,0,0, 2,3,0,{4}});
    test({"-p", "2", "3", "4", "5"}, active{1, 0,0,0,0, 2,3,0,{4, 5}});

    test({"-q"},                     active{1, 1,1,0,1, 0,0,0,{}});
    test({"-q", "2"},                active{1, 0,1,0,1, 2,0,0,{}});
    test({"-q", "2", "3"},           active{1, 0,0,0,1, 2,3,0,{}});
    test({"-q", "2", "3", "4"},      active{1, 0,0,0,0, 2,3,0,{4}});
    test({"-q", "2", "3", "4", "5"}, active{1, 0,0,0,0, 2,3,0,{4, 5}});

    test({"-r"},           active{1, 1,1,0,0, 0,0,0,{}});
    test({"-r", "2"},      active{1, 0,1,0,0, 2,0,0,{}});
    test({"-r", "2", "3"}, active{1, 0,0,0,0, 2,3,0,{}});

    test({"-s"},                active{1, 1,1,0,0, 0,0,0,{}});
    test({"-s", "2"},           active{1, 0,1,0,0, 2,0,0,{}});
    test({"-s", "2", "3" },     active{1, 0,0,0,0, 2,3,0,{}});
    test({"-s", "2", "3", "4"}, active{1, 0,0,0,0, 2,3,4,{}});

    test({"-t"},                active{1, 1,1,1,0, 0,0,0,{}});
    test({"-t", "2"},           active{1, 0,1,1,0, 2,0,0,{}});
    test({"-t", "2", "3" },     active{1, 0,0,1,0, 2,3,0,{}});
    test({"-t", "2", "3", "4"}, active{1, 0,0,0,0, 2,3,4,{}});
}
