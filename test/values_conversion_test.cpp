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

#include <cmath>
#include <limits>
#include <type_traits>

namespace {

//-------------------------------------------------------------------
template<class T, bool = std::is_floating_point<T>::value>
struct equals {
    static bool result(const T& a, const T& b) { return a == b; }
};

template<class T>
struct equals<T,true> {
    static bool result(const T& a, const T& b) {
        if(std::isinf(a) || std::isinf(b)) return a == b;
        return std::abs(a-b) < T(1e-4);
    }
};


//-------------------------------------------------------------------
/** @brief parses 'arg' into a target variable with initial value 'x' */
template<class T>
void test(T x, const std::string& arg, const T& expected)
{
    using namespace clipp;

    auto cli = group( value("", x) );

    run_test({arg.c_str()}, cli, [&]{
        CAPTURE(x, expected);
        CHECK(equals<T>::result(x, expected));
    });
}


//-------------------------------------------------------------------
/** @brief surrounding whitespace must not have an influence */
template<class T>
void test_with_whitespace(const std::string& arg, T expected)
{
    test<T>(T(0), arg, expected);
    test<T>(T(0), "  " + arg + "  ", expected);
}


//-------------------------------------------------------------------
/** @brief value range of T extended by one in both directions */
template<class T, class Wide, bool = (sizeof(Wide) > sizeof(T))>
struct test_clamp {
    static void run() {
        constexpr auto maxv = std::numeric_limits<T>::max();
        test_with_whitespace<T>(std::to_string(maxv), maxv);
        test_with_whitespace<T>(std::to_string(Wide(maxv)+1), maxv);

        if(std::is_signed<T>::value) {
            constexpr auto minv = std::numeric_limits<T>::lowest();
            test_with_whitespace<T>(std::to_string(Wide(minv)-1), minv);
        }
    }
};

template<class T, class Wide>
struct test_clamp<T,Wide,false> {
    static void run() {}
};

} // namespace


//-------------------------------------------------------------------
TEST_CASE("conversion to bool", "[values][conversion]")
{
    test<bool>(false, "",  false);
    test<bool>(false, " ", true);
    test<bool>(false, "0", true);
    test<bool>(false, "1", true);
    test<bool>(false, "a", true);
}


//-------------------------------------------------------------------
TEST_CASE("conversion to char", "[values][conversion]")
{
    SECTION("single characters") {
        test<char>(0, "",  0);
        test<char>(0, " ", ' ');
        test<char>(0, "0", '0');
        test<char>(0, "1", '1');
        test<char>(0, "a", 'a');
    }

    SECTION("numbers") {
        test<char>(0, "11", 11);
        test<char>(0, "65", 65);
        test<char>(0, "127", 127);
        test<char>(0, "128", 127);
        test<char>(0, "-1", -1);
        test<char>(0, "-128", -128);
        test<char>(0, "-129", -128);
    }
}


//-------------------------------------------------------------------
TEST_CASE("conversion to string", "[values][conversion]")
{
    test<std::string>("", "", "");
    test<std::string>("", " ", " ");
    test<std::string>("", "0", "0");
    test<std::string>("", "1", "1");
    test<std::string>("", "a", "a");
    test<std::string>("", "ab", "ab");
    test<std::string>("", "abc", "abc");
}


//-------------------------------------------------------------------
TEMPLATE_TEST_CASE("conversion to numbers", "[values][conversion]",
    unsigned char, unsigned short int, unsigned int,
    unsigned long int, unsigned long long int,
    short int, int, long int, long long int,
    float, double, long double)
{
    using T = TestType;

    test_with_whitespace<T>( "0", T(0));
    test_with_whitespace<T>( "1", T(1));
    test_with_whitespace<T>( "2", T(2));
    test_with_whitespace<T>("66", T(66));

    constexpr auto maxv = std::numeric_limits<T>::max();
    test_with_whitespace<T>(std::to_string(maxv), maxv);

    if(std::is_signed<T>::value) {
        constexpr auto minv = std::numeric_limits<T>::lowest();
        test_with_whitespace<T>(std::to_string(minv), minv);
    }
    else {
        test_with_whitespace<T>("-1", T(0));
    }
}


//-------------------------------------------------------------------
TEMPLATE_TEST_CASE("out of range unsigned integers are clamped", "[values][conversion]",
    unsigned char, unsigned short int, unsigned int, unsigned long int)
{
    test_clamp<TestType,unsigned long long int>::run();
}

TEMPLATE_TEST_CASE("out of range signed integers are clamped", "[values][conversion]",
    char, short int, int, long int)
{
    test_clamp<TestType,long long int>::run();
}
