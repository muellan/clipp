/*****************************************************************************
 *
 * CLIPP - command line interfaces for modern C++
 *
 * released under MIT license
 *
 * (c) 2017-2026 André Müller; foss@andremueller-online.de
 *
 *****************************************************************************/

//<Windows.h> defines 'min' and 'max' as macros (issue 51)
//Standard library headers must be included first,
//because not all of them can cope with these macros.
#include <algorithm>
#include <cctype>
#include <cstddef>
#include <cstdlib>
#include <cstring>
#include <functional>
#include <initializer_list>
#include <iterator>
#include <limits>
#include <memory>
#include <ostream>
#include <sstream>
#include <stack>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

#undef min
#undef max
#define min(a,b) (((a) < (b)) ? (a) : (b))
#define max(a,b) (((a) > (b)) ? (a) : (b))

#include "../include/clipp.h"

#undef min
#undef max

#include "catch2/catch.hpp"


//-------------------------------------------------------------------
TEST_CASE("header can be used if min and max are macros", "[windows][issue 51]")
{
    using namespace clipp;
    short n = 0;
    const auto cli = group{option("-n", "--number") & value("n", n)};
    CHECK(bool(parse({"-n", "99999"}, cli)));
    CHECK(n == 32767);
    CHECK(usage_lines(cli, "exe", doc_formatting{}.first_column(0)).str() == "exe [-n <n>]");
}
