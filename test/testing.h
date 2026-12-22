/*****************************************************************************
 *
 * CLIPP - command line interfaces for modern C++
 *
 * released under MIT license
 *
 * (c) 2017-2026 André Müller; foss@andremueller-online.de
 *
 *****************************************************************************/

#ifndef CLIPP_TESTING_H_
#define CLIPP_TESTING_H_

//don't include anything else before the test subject
#include "../include/clipp.h"

#include "catch2/catch.hpp"

#include <initializer_list>
#include <iterator>
#include <ostream>
#include <string>
#include <vector>


/*************************************************************************//**
 *
 * @brief prints the members of a test result, so that Catch2 can show
 *        expected and actual values if a check fails
 *
 *****************************************************************************/
inline std::ostream&
print_members(std::ostream& os) { return os; }

template<class T, class... Ts>
std::ostream&
print_members(std::ostream& os, const T& x, const Ts&... xs)
{
    os << Catch::Detail::stringify(x) << (sizeof...(xs) > 0 ? " " : "");
    return print_members(os, xs...);
}



/*************************************************************************//**
 *
 * @brief returns command line arguments as they would be typed
 *
 *****************************************************************************/
inline std::string
to_string(std::initializer_list<const char*> args)
{
    std::string s;
    for(const auto& a : args) {
        if(!s.empty()) s += ' ';
        s += '"';
        s += a;
        s += '"';
    }
    return s;
}



/*************************************************************************//**
 *
 * @brief returns wrapped/nested variants of the input command line interface
 *
 *****************************************************************************/
template<class CLI>
std::vector<CLI>
wrapped_variants(const CLI& cli)
{
    using namespace clipp;
    return {
        /* 1*/ cli
        ,
        /* 2*/ group{cli}
        ,
        /* 3*/ group{group{cli}}
        ,
        /* 4*/ group{option("?a?"), cli}
        ,
        /* 5*/ group{cli, option("?a?")}
        ,
        /* 6*/ group{option("?b?"), cli, option("?a?")}
        ,
        /* 7*/ group{group{option("?a?")}, cli}
        ,
        /* 8*/ group{cli, group{option("?a?")}}
        ,
        /* 9*/ group{option("?a?"), group{cli}}
        ,
        /*10*/ group{group{cli}, option("?a?")}
        ,
        /*11*/ group{option("?b?"), group{cli}, option("?a?")}
    };
}



/*************************************************************************//**
 *
 * @brief parses the arguments with differently wrapped variants of
 *        the original input CLI
 *
 * @param initialize  resets all target variables; called before each parsing
 * @param check       CHECKs the target variables; called after each parsing
 *
 *****************************************************************************/
template<class CLI, class Initialize, class Check>
void run_wrapped_variants(
    std::initializer_list<const char*> args,
    const CLI& cli,
    Initialize&& initialize,
    Check&& check)
{
    INFO("arguments: " << to_string(args));

    int variant = 0;
    for(const auto& wrappedCli : wrapped_variants(cli)) {
        ++variant;
        INFO("interface variant: " << variant);

        initialize();
        clipp::parse(args, wrappedCli);
        check();
    }
}



/*************************************************************************//**
 *
 * @brief parses the arguments with the unmodified CLI
 *
 * @param check  CHECKs the target variables; called after parsing
 *
 *****************************************************************************/
template<class CLI, class Check>
void run_test(
    std::initializer_list<const char*> args,
    const CLI& cli,
    Check&& check)
{
    INFO("arguments: " << to_string(args));

    clipp::parse(args, cli);
    check();
}


#endif
