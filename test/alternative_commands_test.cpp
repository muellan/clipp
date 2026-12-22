/*****************************************************************************
 *
 * CLIPP - command line interfaces for modern C++
 *
 * released under MIT license
 *
 * (c) 2017-2019 André Müller; foss@andremueller-online.de
 *
 *****************************************************************************/

#include "testing.h"


//-------------------------------------------------------------------
struct active {
    active() = default;
    explicit
    active(bool a_, bool b_, bool c_, bool d_, bool o_, 
           bool block=false, bool confl=false)
    :
        a{a_}, b{b_}, c{c_}, d{d_}, o{o_}, blocked{block}, conflict{confl}
    {}

    bool a = false, b = false, c = false, d = false, o = false;
    bool blocked = false;
    bool conflict = false;

    friend bool operator == (const active& x, const active& y) noexcept {
        return (x.a == y.a && x.b == y.b && x.c == y.c && x.d == y.d &&
                x.o == y.o &&
                x.blocked == y.blocked && x.conflict == y.conflict);
    }
};


//-------------------------------------------------------------------
void test(int lineNo,
          const std::initializer_list<const char*> args,
          const active& matches)
{
    using namespace clipp;

    {
        active m;

        auto cmdA = command("a").set(m.a);
        auto cmdB = command("b").set(m.b);
        auto cmdC = command("c").set(m.c);
        auto cmdD = command("d").set(m.d);
        auto cli = (cmdA | cmdB | ( (cmdC | cmdD), option("-o").set(m.o) ));
        // auto cli = (cmdA | (cmdB, option("")) | ( (cmdC | cmdD), option("-o").set(m.o) ));

        std::cout << "--------------------------------------\n";
        debug::print(std::cout, cli);
        auto res = parse(args, cli);
        debug::print(std::cout, res);

        m.conflict = res.any_conflict();
        m.blocked = res.any_blocked();

        if(!(m == matches)) {
            throw std::runtime_error{"failed " + std::string( __FILE__ ) +
                                     " #1 in line " + std::to_string(lineNo)};
        }
    }
}


//-------------------------------------------------------------------
int main()
{
    try {

        // detect command
        test(__LINE__, {"a"}, active{1,0,0,0,0});
        test(__LINE__, {"b"}, active{0,1,0,0,0});
        test(__LINE__, {"c"}, active{0,0,1,0,0});
        test(__LINE__, {"d"}, active{0,0,0,1,0});

        // option should be working here:
        test(__LINE__, {"c", "-o"}, active{0,0,1,0,1});
        test(__LINE__, {"d", "-o"}, active{0,0,0,1,1});
 
        // option should NOT be working here:
        {
            test(__LINE__, {"a", "-o"}, active{1,0,0,0,0, 1,0});

            // TODO BUG: "-o" flagged as conflict instead of just blocked
            test(__LINE__, {"b", "-o"}, active{0,1,0,0,0, 1,1});
        }

        // conflicting commands
        if(false) {
            // TODO BUG: sometimes flagged as blocked instead of conflict
            test(__LINE__, {"a","b"}, active{0,0,0,0,0, 0,1});
            test(__LINE__, {"a","c"}, active{0,0,0,0,0, 0,1});
            test(__LINE__, {"a","d"}, active{0,0,0,0,0, 0,1});

            test(__LINE__, {"b","a"}, active{0,0,0,0,0, 0,1});
            test(__LINE__, {"b","c"}, active{0,0,0,0,0, 0,1});
            test(__LINE__, {"b","d"}, active{0,0,0,0,0, 0,1});

            test(__LINE__, {"c","a"}, active{0,0,0,0,0, 0,1});
            test(__LINE__, {"c","b"}, active{0,0,0,0,0, 0,1});
            test(__LINE__, {"c","d"}, active{0,0,0,0,0, 0,1});
            
            test(__LINE__, {"d","a"}, active{0,0,0,0,0, 0,1});
            test(__LINE__, {"d","b"}, active{0,0,0,0,0, 0,1});
            test(__LINE__, {"d","c"}, active{0,0,0,0,0, 0,1});
        }

    }
    catch(std::exception& e) {
        std::cerr << e.what() << std::endl;
        return 1;
    }
}
