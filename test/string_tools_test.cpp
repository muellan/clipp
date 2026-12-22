/*****************************************************************************
 *
 * CLIPP - command line interfaces for modern C++
 *
 * released under MIT license
 *
 * (c) 2017-2026 André Müller; foss@andremueller-online.de
 *
 *****************************************************************************/

#include "testing.h"

namespace {

using std::string;

//-------------------------------------------------------------------
/** @brief matched part of a string or "<none>" */
string matched(const string& s, const clipp::subrange& r) {
    return r ? s.substr(r.at(), r.length()) : "<none>";
}

string number_in(const string& s) {
    return matched(s, clipp::str::first_number_match(s));
}

string integer_in(const string& s) {
    return matched(s, clipp::str::first_integer_match(s));
}

} // namespace


//-------------------------------------------------------------------
TEST_CASE("removal of whitespace", "[str]")
{
    using namespace clipp::str;

    string s = " \t a b \n";
    SECTION("triml")     { triml(s);     CHECK(s == "a b \n"); }
    SECTION("trimr")     { trimr(s);     CHECK(s == " \t a b"); }
    SECTION("trim")      { trim(s);      CHECK(s == "a b"); }
    SECTION("remove_ws") { remove_ws(s); CHECK(s == "ab"); }

    SECTION("only whitespace") { s = "  \t"; trim(s); CHECK(s == ""); }
    SECTION("empty")           { s = "";     trim(s); CHECK(s == ""); }
    SECTION("non-ASCII characters") {
        s = " \xC3\xA4\xFF ";
        trim(s);
        CHECK(s == "\xC3\xA4\xFF");
    }
}


//-------------------------------------------------------------------
TEST_CASE("prefix and postfix detection", "[str]")
{
    using namespace clipp::str;

    CHECK(has_prefix(string("--abc"), string("--")));
    CHECK(has_prefix(string("abc"), string("")));
    CHECK_FALSE(has_prefix(string("abc"), string("b")));
    CHECK_FALSE(has_prefix(string("a"), string("ab")));

    CHECK(has_postfix(string("abc"), string("bc")));
    CHECK(has_postfix(string("abc"), string("")));
    CHECK_FALSE(has_postfix(string("abc"), string("b")));
    //postfix occurs more than once
    CHECK(has_postfix(string("a=b="), string("=")));
    CHECK(has_postfix(string("aaa"), string("a")));
}


//-------------------------------------------------------------------
TEST_CASE("longest common prefix", "[str]")
{
    using clipp::arg_list;
    using clipp::str::longest_common_prefix;

    CHECK(longest_common_prefix(arg_list{}) == "");
    CHECK(longest_common_prefix(arg_list{"abc"}) == "abc");
    CHECK(longest_common_prefix(arg_list{"--ab", "--ac", "--a"}) == "--a");
    CHECK(longest_common_prefix(arg_list{"-a", "b"}) == "");
    CHECK(longest_common_prefix(arg_list{"-a", ""}) == "");
}


//-------------------------------------------------------------------
TEST_CASE("substring matches", "[str]")
{
    using namespace clipp;

    CHECK(matched("abcde", str::substring_match(string("abcde"), string("cd"))) == "cd");
    CHECK_FALSE(str::substring_match(string("abc"), string("x")));
    CHECK_FALSE(str::substring_match(string("abc"), string("")));

    CHECK(str::longest_prefix_match(string("--abc"), arg_list{"-", "--a", "--"}).length() == 3);
    CHECK_FALSE(str::longest_prefix_match(string("x--a"), arg_list{"--a"}));
    CHECK(str::longest_substring_match(string("x--ab"), arg_list{"a", "--a"}).at() == 1);
}


//-------------------------------------------------------------------
TEST_CASE("numbers in strings", "[str]")
{
    CHECK(number_in("12") == "12");
    CHECK(number_in("-1.5") == "-1.5");
    CHECK(number_in("+1.5e-3") == "+1.5e-3");
    CHECK(number_in("2E5") == "2E5");
    CHECK(number_in("5.") == "5.");
    CHECK(number_in(".5") == ".5");
    CHECK(number_in("-.5e2") == "-.5e2");
    CHECK(number_in("1,000,000.5") == "1,000,000.5");

    SECTION("surrounded by other characters") {
        CHECK(number_in("abc12.3def") == "12.3");
        CHECK(number_in("  12") == "12");
        CHECK(number_in("x-7") == "-7");
        CHECK(number_in("1.2.3") == "1.2");
        CHECK(number_in("--5") == "-5");
    }
    SECTION("incomplete parts are not included") {
        CHECK(number_in("1e") == "1");
        CHECK(number_in("1e+") == "1");
        CHECK(number_in("1,,2") == "1");
        CHECK(number_in("1,") == "1");
    }
    SECTION("no number") {
        for(auto s : {"", " ", "-", "+", ".", "-.", "e", "-e", "e+", ",", "abc", "\xFF"}) {
            INFO(s);
            CHECK(number_in(s) == "<none>");
            CHECK_FALSE(clipp::str::represents_number(string(s)));
        }
    }
}


//-------------------------------------------------------------------
TEST_CASE("integers in strings", "[str]")
{
    CHECK(integer_in("12") == "12");
    CHECK(integer_in("-12") == "-12");
    CHECK(integer_in("+1,000") == "+1,000");
    CHECK(integer_in("a5b") == "5");
    CHECK(integer_in("1.5") == "1");
    CHECK(integer_in("-") == "<none>");
    CHECK(integer_in("-,1") == "1");
    CHECK(integer_in("") == "<none>");

    CHECK(clipp::str::represents_integer(string("-12")));
    CHECK_FALSE(clipp::str::represents_integer(string("1.2")));
    CHECK_FALSE(clipp::str::represents_integer(string("12a")));
}


//-------------------------------------------------------------------
TEST_CASE("built-in match functions", "[match]")
{
    using namespace clipp;

    CHECK(match::any(""));
    CHECK_FALSE(match::none("a"));
    CHECK(match::nonempty("a"));
    CHECK_FALSE(match::nonempty(""));

    CHECK(match::alphanumeric("a1B"));
    CHECK_FALSE(match::alphanumeric("a-"));
    CHECK_FALSE(match::alphanumeric(""));
    CHECK(match::alphabetic("aB"));
    CHECK_FALSE(match::alphabetic("a1"));
    CHECK_FALSE(match::alphabetic(""));

    CHECK_FALSE(match::none_of("a", "b")("b"));
    CHECK(match::none_of("a", "b")("c"));
    CHECK_FALSE(match::none_of(arg_list{"x"})("x"));

    CHECK(match::numbers{}("-1.5").length() == 4);
    CHECK(match::numbers{',', '.'}("1.000,5").length() == 7);
    CHECK(match::integers{'\''}("1'000").length() == 5);
    CHECK(match::positive_integers{}("5"));
    CHECK(match::positive_integers{}("+5"));
    CHECK_FALSE(match::positive_integers{}("-5"));
    CHECK_FALSE(match::positive_integers{}(" -5"));

    CHECK(match::substring{"bc"}("abcd").at() == 1);
    CHECK(match::prefix{"-"}("-a"));
    CHECK_FALSE(match::prefix{"-"}("a-"));
    CHECK(match::prefix_not{"-"}("a-"));

    CHECK(match::length{2}("ab"));
    CHECK_FALSE(match::length{2}("abc"));
    CHECK(match::length(1,3)("abc"));
    CHECK_FALSE(match::length(1,3)(""));
    CHECK(match::min_length(2)("abc"));
    CHECK_FALSE(match::min_length(2)("a"));
    CHECK(match::max_length(2)("ab"));
    CHECK_FALSE(match::max_length(2)("abc"));
}


//-------------------------------------------------------------------
TEST_CASE("arguments are not split into independent values", "[match]")
{
    using namespace clipp;
    std::string x, y;

    auto cli = (integer("x", x), opt_value("y", y));
    CHECK_FALSE(parse({"12abc"}, cli));
    CHECK(bool(parse({"12", "abc"}, cli)));
    CHECK((x == "12" && y == "abc"));

    //but they can be attached to flags
    auto opt = group{option("-n") & integer("x", x) & opt_value("y", y)};
    CHECK(bool(parse({"-n12", "z"}, opt)));
    CHECK((x == "12" && y == "z"));
}


//-------------------------------------------------------------------
TEST_CASE("split numbers are joined only after flags", "[values]")
{
    using namespace clipp;
    std::string a, b;

    auto opt = group{option("-n") & value("a", a)};
    CHECK(bool(parse({"-n12", ".5"}, opt)));
    CHECK(a == "12.5");

    auto files = (value("a", a), value("b", b));
    CHECK(bool(parse({"file1", ".5"}, files)));
    CHECK((a == "file1" && b == ".5"));
    CHECK(bool(parse({"1.5", ".5"}, files)));
    CHECK((a == "1.5" && b == ".5"));
}


//-------------------------------------------------------------------
TEST_CASE("custom filters from the README", "[match][readme]")
{
    using namespace clipp;

    SECTION("predicate") {
        auto is_char = [](const string& arg) { return arg.size() == 1 && std::isalpha(arg[0]); };
        char lbl = ' ';
        auto cli = command("auto") | (command("label"), value(is_char, "character", lbl));
        CHECK(bool(parse({"auto"}, cli)));
        CHECK(bool(parse({"label", "x"}, cli)));
        CHECK(lbl == 'x');
        CHECK_FALSE(parse({"label", "xy"}, cli));
        CHECK_FALSE(parse({"label", "1"}, cli));
    }

    SECTION("substring matcher") {
        const auto tag_name = [](const string& arg) {
            if(arg.size() < 6 || arg[0] != '<' || arg[1] == '/') return subrange{};
            auto end = arg.find(">", 1);
            if(end == string::npos) return subrange{};
            auto name = arg.substr(1, end-1);
            auto close = string("</") + name + ">";
            auto start = arg.find(close, end+1);
            if(start == string::npos) return subrange{};
            return subrange{0, start + close.size()};
        };
        std::vector<string> tags;
        auto cli = joinable(values(tag_name, "tag").call([&](const string& arg) {
            tags.push_back(arg.substr(1, arg.find(">")-1)); }));

        CHECK(bool(parse({"<b>x</b><i>y</i>", "<p></p>"}, cli)));
        CHECK(tags == (std::vector<string>{"b", "i", "p"}));
        CHECK_FALSE(parse({"<b>x</i>"}, cli));
    }
}
