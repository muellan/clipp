/*****************************************************************************
 *  ___  _    _   ___ ___
 * |  _|| |  | | | _ \ _ \   CLIPP - command line interfaces for modern C++
 * | |_ | |_ | | |  _/  _/   version 1.5.4
 * |___||___||_| |_| |_|     https://github.com/muellan/clipp
 *
 * Licensed under the MIT License <http://opensource.org/licenses/MIT>.
 * Copyright (c) 2017-2026 André Müller <foss@andremueller-online.de>
 *
 * ---------------------------------------------------------------------------
 * Permission is hereby granted, free of charge, to any person obtaining a
 * copy of this software and associated documentation files (the "Software"),
 * to deal in the Software without restriction, including without limitation
 * the rights to use, copy, modify, merge, publish, distribute, sublicense,
 * and/or sell copies of the Software, and to permit persons to whom the
 * Software is furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in
 * all copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS
 * OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL
 * THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR
 * OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE,
 * ARISING FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR
 * OTHER DEALINGS IN THE SOFTWARE.
 *
 *****************************************************************************/

#ifndef AM_CLIPP_H__
#define AM_CLIPP_H__

#include <cstring>
#include <string>
#include <cstdlib>
#include <cstddef>
#include <cstdint>
#include <cctype>
#include <memory>
#include <vector>
#include <limits>
#include <stack>
#include <algorithm>
#include <sstream>
#include <utility>
#include <iterator>
#include <functional>
#include <initializer_list>
#include <ostream>
#include <type_traits>

//MSVC reports the actual C++ version only in _MSVC_LANG by default
#if __cplusplus >= 201703L || (defined(_MSVC_LANG) && _MSVC_LANG >= 201703L)
    #define CLIPP_HAS_STD_OPTIONAL
    #include <optional>
#endif


/*************************************************************************//**
 *
 * @brief primary namespace
 *
 *****************************************************************************/
namespace clipp {



/*****************************************************************************
 *
 * basic constants and datatype definitions
 *
 *****************************************************************************/
using arg_index = int;

using arg_string = std::string;
using doc_string = std::string;

using arg_list  = std::vector<arg_string>;



/*************************************************************************//**
 *
 * @brief tristate
 *
 *****************************************************************************/
enum class tri : char { no, yes, either };

inline constexpr bool operator == (tri t, bool b) noexcept {
    return b ? t != tri::no : t != tri::yes;
}
inline constexpr bool operator == (bool b, tri t) noexcept { return  (t == b); }
inline constexpr bool operator != (tri t, bool b) noexcept { return !(t == b); }
inline constexpr bool operator != (bool b, tri t) noexcept { return !(t == b); }



/*************************************************************************//**
 *
 * @brief (start,size) index range
 *
 *****************************************************************************/
class subrange {
public:
    using size_type = arg_string::size_type;

    /** @brief default: no match */
    explicit constexpr
    subrange() noexcept :
        at_{arg_string::npos}, length_{0}
    {}

    /** @brief match length & position within subject string */
    explicit constexpr
    subrange(size_type pos, size_type len) noexcept :
        at_{pos}, length_{len}
    {}

    /** @brief position of the match within the subject string */
    constexpr size_type at()     const noexcept { return at_; }
    /** @brief length of the matching subsequence */
    constexpr size_type length() const noexcept { return length_; }

    /** @brief returns true, if query string is a prefix of the subject string */
    constexpr bool prefix() const noexcept {
        return at_ == 0;
    }

    /** @brief returns true, if query is a substring of the query string */
    constexpr explicit operator bool () const noexcept {
        return at_ != arg_string::npos;
    }

private:
    size_type at_;
    size_type length_;
};



/*************************************************************************//**
 *
 * @brief match predicates
 *
 *****************************************************************************/
using match_predicate = std::function<bool(const arg_string&)>;
using match_function  = std::function<subrange(const arg_string&)>;






/*************************************************************************//**
 *
 * @brief type traits (NOT FOR DIRECT USE IN CLIENT CODE!)
 *        no interface guarantees; might be changed or removed in the future
 *
 *****************************************************************************/
namespace traits {

/*************************************************************************//**
 *
 * @brief function (class) signature type trait
 *
 *****************************************************************************/
template<class Fn, class Ret, class... Args>
constexpr auto
check_is_callable(int) -> decltype(
    std::declval<Fn>()(std::declval<Args>()...),
    std::integral_constant<bool,
        std::is_same<Ret,
            decltype(std::declval<Fn>()(std::declval<Args>()...))>::value>{} );

template<class,class,class...>
constexpr auto
check_is_callable(long) -> std::false_type;

template<class Fn, class Ret>
constexpr auto
check_is_callable_without_arg(int) -> decltype(
    std::declval<Fn>()(),
    std::integral_constant<bool,
        std::is_same<Ret,decltype(std::declval<Fn>()())>::value>{} );

template<class,class>
constexpr auto
check_is_callable_without_arg(long) -> std::false_type;



template<class Fn, class... Args>
constexpr auto
check_is_void_callable(int) -> decltype(
    std::declval<Fn>()(std::declval<Args>()...), std::true_type{});

template<class,class,class...>
constexpr auto
check_is_void_callable(long) -> std::false_type;

template<class Fn>
constexpr auto
check_is_void_callable_without_arg(int) -> decltype(
    std::declval<Fn>()(), std::true_type{});

template<class>
constexpr auto
check_is_void_callable_without_arg(long) -> std::false_type;



template<class Fn, class Ret>
struct is_callable;


template<class Fn, class Ret, class... Args>
struct is_callable<Fn, Ret(Args...)> :
    decltype(check_is_callable<Fn,Ret,Args...>(0))
{};

template<class Fn, class Ret>
struct is_callable<Fn,Ret()> :
    decltype(check_is_callable_without_arg<Fn,Ret>(0))
{};


template<class Fn, class... Args>
struct is_callable<Fn, void(Args...)> :
    decltype(check_is_void_callable<Fn,Args...>(0))
{};

template<class Fn>
struct is_callable<Fn,void()> :
    decltype(check_is_void_callable_without_arg<Fn>(0))
{};



/*************************************************************************//**
 *
 * @brief input range type trait
 *
 *****************************************************************************/
template<class T>
constexpr auto
check_is_input_range(int) -> decltype(
    begin(std::declval<T>()), end(std::declval<T>()),
    std::true_type{});

template<class T>
constexpr auto
check_is_input_range(char) -> decltype(
    std::begin(std::declval<T>()), std::end(std::declval<T>()),
    std::true_type{});

template<class>
constexpr auto
check_is_input_range(long) -> std::false_type;

template<class T>
struct is_input_range :
    decltype(check_is_input_range<T>(0))
{};



/*************************************************************************//**
 *
 * @brief size() member type trait
 *
 *****************************************************************************/
template<class T>
constexpr auto
check_has_size_getter(int) ->
    decltype(std::declval<T>().size(), std::true_type{});

template<class>
constexpr auto
check_has_size_getter(long) -> std::false_type;

template<class T>
struct has_size_getter :
    decltype(check_has_size_getter<T>(0))
{};

} // namespace traits






/*************************************************************************//**
 *
 * @brief helpers (NOT FOR DIRECT USE IN CLIENT CODE!)
 *        no interface guarantees; might be changed or removed in the future
 *
 *****************************************************************************/
namespace detail {


/*************************************************************************//**
 * @brief forwards string to first non-whitespace char;
 *        std string -> unsigned conv yields max value, but we want 0;
 *        also checks for nullptr
 *****************************************************************************/
inline bool
fwd_to_unsigned_int(const char*& s)
{
    if(!s) return false;
    while(std::isspace(static_cast<unsigned char>(*s))) ++s;
    return s[0] && s[0] != '-';
}


/*************************************************************************//**
 *
 * @brief value limits clamping
 *
 *****************************************************************************/
template<class T, class V, bool = (sizeof(V) > sizeof(T))>
struct limits_clamped {
    static T from(const V& v) {
        if(v >= V((std::numeric_limits<T>::max)())) {
            return (std::numeric_limits<T>::max)();
        }
        if(v <= V(std::numeric_limits<T>::lowest())) {
            return std::numeric_limits<T>::lowest();
        }
        return T(v);
    }
};

template<class T, class V>
struct limits_clamped<T,V,false> {
    static T from(const V& v) { return T(v); }
};


/*************************************************************************//**
 *
 * @brief returns value of v as a T, clamped at T's maximum
 *
 *****************************************************************************/
template<class T, class V>
inline T clamped_on_limits(const V& v) {
    return limits_clamped<T,V>::from(v);
}




/*************************************************************************//**
 *
 * @brief type conversion helpers
 *
 *****************************************************************************/
template<class T>
struct make {
    static inline T from(const char* s) {
        //a conversion from const char* to T must exist
        return static_cast<T>(s);
    }
};

template<>
struct make<bool> {
    static inline bool from(const char* s) {
        if(!s) return false;
        return static_cast<bool>(s);
    }
};

template<>
struct make<unsigned char> {
    static inline unsigned char from(const char* s) {
        if(!fwd_to_unsigned_int(s)) return (0);
        return clamped_on_limits<unsigned char>(std::strtoull(s,nullptr,10));
    }
};

template<>
struct make<unsigned short int> {
    static inline unsigned short int from(const char* s) {
        if(!fwd_to_unsigned_int(s)) return (0);
        return clamped_on_limits<unsigned short int>(std::strtoull(s,nullptr,10));
    }
};

template<>
struct make<unsigned int> {
    static inline unsigned int from(const char* s) {
        if(!fwd_to_unsigned_int(s)) return (0);
        return clamped_on_limits<unsigned int>(std::strtoull(s,nullptr,10));
    }
};

template<>
struct make<unsigned long int> {
    static inline unsigned long int from(const char* s) {
        if(!fwd_to_unsigned_int(s)) return (0);
        return clamped_on_limits<unsigned long int>(std::strtoull(s,nullptr,10));
    }
};

template<>
struct make<unsigned long long int> {
    static inline unsigned long long int from(const char* s) {
        if(!fwd_to_unsigned_int(s)) return (0);
        return clamped_on_limits<unsigned long long int>(std::strtoull(s,nullptr,10));
    }
};

template<>
struct make<char> {
    static inline char from(const char* s) {
        //parse as single character?
        const auto n = std::strlen(s);
        if(n == 1) return s[0];
        //parse as integer
        return clamped_on_limits<char>(std::strtoll(s,nullptr,10));
    }
};

template<>
struct make<short int> {
    static inline short int from(const char* s) {
        return clamped_on_limits<short int>(std::strtoll(s,nullptr,10));
    }
};

template<>
struct make<int> {
    static inline int from(const char* s) {
        return clamped_on_limits<int>(std::strtoll(s,nullptr,10));
    }
};

template<>
struct make<long int> {
    static inline long int from(const char* s) {
        return clamped_on_limits<long int>(std::strtoll(s,nullptr,10));
    }
};

template<>
struct make<long long int> {
    static inline long long int from(const char* s) {
        return (std::strtoll(s,nullptr,10));
    }
};

template<>
struct make<float> {
    static inline float from(const char* s) {
        return (std::strtof(s,nullptr));
    }
};

template<>
struct make<double> {
    static inline double from(const char* s) {
        return (std::strtod(s,nullptr));
    }
};

template<>
struct make<long double> {
    static inline long double from(const char* s) {
        return (std::strtold(s,nullptr));
    }
};

template<>
struct make<std::string> {
    static inline std::string from(const char* s) {
        return std::string(s);
    }
};



/*************************************************************************//**
 *
 * @brief assigns boolean constant to one or multiple target objects
 *
 *****************************************************************************/
template<class T, class V = T>
class assign_value
{
public:
    template<class X>
    explicit constexpr
    assign_value(T& target, X&& value) noexcept :
        t_{std::addressof(target)}, v_{std::forward<X>(value)}
    {}

    void operator () () const {
        if(t_) *t_ = v_;
    }

private:
    T* t_;
    V v_;
};



/*************************************************************************//**
 *
 * @brief flips bools
 *
 *****************************************************************************/
class flip_bool
{
public:
    explicit constexpr
    flip_bool(bool& target) noexcept :
        b_{&target}
    {}

    void operator () () const {
        if(b_) *b_ = !*b_;
    }

private:
    bool* b_;
};



/*************************************************************************//**
 *
 * @brief increments using operator ++
 *
 *****************************************************************************/
template<class T>
class increment
{
public:
    explicit constexpr
    increment(T& target) noexcept : t_{std::addressof(target)} {}

    void operator () () const {
        if(t_) ++(*t_);
    }

private:
    T* t_;
};



/*************************************************************************//**
 *
 * @brief decrements using operator --
 *
 *****************************************************************************/
template<class T>
class decrement
{
public:
    explicit constexpr
    decrement(T& target) noexcept : t_{std::addressof(target)} {}

    void operator () () const {
        if(t_) --(*t_);
    }

private:
    T* t_;
};



/*************************************************************************//**
 *
 * @brief increments by a fixed amount using operator +=
 *
 *****************************************************************************/
template<class T>
class increment_by
{
public:
    explicit constexpr
    increment_by(T& target, T by) noexcept :
        t_{std::addressof(target)}, by_{std::move(by)}
    {}

    void operator () () const {
        if(t_) (*t_) += by_;
    }

private:
    T* t_;
    T by_;
};




/*************************************************************************//**
 *
 * @brief makes a value from a string and assigns it to an object
 *
 *****************************************************************************/
template<class T>
class map_arg_to
{
public:
    explicit constexpr
    map_arg_to(T& target) noexcept : t_{std::addressof(target)} {}

    void operator () (const char* s) const {
        if(t_ && s) *t_ = detail::make<T>::from(s);
    }

private:
    T* t_;
};


//-------------------------------------------------------------------
/**
 * @brief specialization for vectors: append element
 */
template<class T>
class map_arg_to<std::vector<T>>
{
public:
    map_arg_to(std::vector<T>& target): t_{std::addressof(target)} {}

    void operator () (const char* s) const {
        if(t_ && s) t_->push_back(detail::make<T>::from(s));
    }

private:
    std::vector<T>* t_;
};


//-------------------------------------------------------------------
/**
 * @brief specialization for bools:
 *        set to true regardless of string content
 */
template<>
class map_arg_to<bool>
{
public:
    map_arg_to(bool& target): t_{&target} {}

    void operator () (const char* s) const {
        if(t_ && s) *t_ = true;
    }

private:
    bool* t_;
};


#ifdef CLIPP_HAS_STD_OPTIONAL
//-------------------------------------------------------------------
/**
 * @brief returns false, if the target type is a number type, but the string
 *        doesn't start with a number that could be converted
 */
template<class T>
bool is_convertible_arg([[maybe_unused]] const char* s)
{
    if constexpr (std::is_arithmetic<T>::value && !std::is_same<T,bool>::value) {
        if constexpr (std::is_same<T,char>::value) {
            if(std::strlen(s) == 1) return true;
        }
        if constexpr (std::is_unsigned<T>::value) {
            if(!fwd_to_unsigned_int(s)) return false;
        }
        char* end = nullptr;
        if constexpr (std::is_floating_point<T>::value) {
            (void) std::strtold(s, &end);
        } else {
            (void) std::strtoll(s, &end, 10);
        }
        return end != s;
    }
    else {
        return true;
    }
}

//-------------------------------------------------------------------
/**
 * @brief specialization for optionals (requires C++17):
 *        only engaged, if there is a value that can be converted
 */
template<class T>
class map_arg_to<std::optional<T>>
{
public:
    map_arg_to(std::optional<T>& target): t_{std::addressof(target)} {}

    void operator () (const char* s) const {
        if(t_ && s && is_convertible_arg<T>(s)) *t_ = detail::make<T>::from(s);
    }

private:
    std::optional<T>* t_;
};

//-------------------------------------------------------------------
/**
 * @brief specialization for optional vectors: append element
 */
template<class T>
class map_arg_to<std::optional<std::vector<T>>>
{
public:
    map_arg_to(std::optional<std::vector<T>>& target):
        t_{std::addressof(target)}
    {}

    void operator () (const char* s) const {
        if(!t_ || !s) return;
        if(!*t_) t_->emplace();
        map_arg_to<std::vector<T>>{**t_}(s);
    }

private:
    std::optional<std::vector<T>>* t_;
};
#endif


} // namespace detail






/*************************************************************************//**
 *
 * @brief string matching and processing tools
 *
 *****************************************************************************/

namespace str {


/*************************************************************************//**
 *
 * @brief converts string to value of target type 'T'
 *
 *****************************************************************************/
template<class T>
T make(const arg_string& s)
{
    return detail::make<T>::from(s.data());
}



/*************************************************************************//**
 *
 * @brief removes trailing whitespace from string
 *
 *****************************************************************************/
template<class C, class T, class A>
inline void
trimr(std::basic_string<C,T,A>& s)
{
    if(s.empty()) return;

    s.erase(
        std::find_if_not(s.rbegin(), s.rend(),
                         [](C c) { return std::isspace(static_cast<unsigned char>(c)); } ).base(),
        s.end() );
}


/*************************************************************************//**
 *
 * @brief removes leading whitespace from string
 *
 *****************************************************************************/
template<class C, class T, class A>
inline void
triml(std::basic_string<C,T,A>& s)
{
    if(s.empty()) return;

    s.erase(
        s.begin(),
        std::find_if_not(s.begin(), s.end(),
                         [](C c) { return std::isspace(static_cast<unsigned char>(c)); })
    );
}


/*************************************************************************//**
 *
 * @brief removes leading and trailing whitespace from string
 *
 *****************************************************************************/
template<class C, class T, class A>
inline void
trim(std::basic_string<C,T,A>& s)
{
    triml(s);
    trimr(s);
}


/*************************************************************************//**
 *
 * @brief removes all whitespaces from string
 *
 *****************************************************************************/
template<class C, class T, class A>
inline void
remove_ws(std::basic_string<C,T,A>& s)
{
    if(s.empty()) return;

    s.erase(std::remove_if(s.begin(), s.end(),
                           [](C c) { return std::isspace(static_cast<unsigned char>(c)); }),
            s.end() );
}


/*************************************************************************//**
 *
 * @brief returns true, if the 'prefix' argument
 *        is a prefix of the 'subject' argument
 *
 *****************************************************************************/
template<class C, class T, class A>
inline bool
has_prefix(const std::basic_string<C,T,A>& subject,
           const std::basic_string<C,T,A>& prefix)
{
    if(prefix.size() > subject.size()) return false;
    return subject.compare(0, prefix.size(), prefix) == 0;
}


/*************************************************************************//**
 *
 * @brief converts ASCII letters to lower case;
 *        all other characters are left unchanged regardless of the locale
 *
 *****************************************************************************/
template<class C>
inline C
ascii_lower(C c) noexcept
{
    return (c >= C('A') && c <= C('Z')) ? C(c - C('A') + C('a')) : c;
}

//-------------------------------------------------------------------
template<class C, class T, class A>
inline std::basic_string<C,T,A>
ascii_lower(std::basic_string<C,T,A> s)
{
    for(auto& c : s) c = ascii_lower(c);
    return s;
}


/*************************************************************************//**
 *
 * @brief returns true, if the 'prefix' argument is a prefix of the
 *        'subject' argument; ignores the case of ASCII letters
 *
 *****************************************************************************/
template<class C, class T, class A>
inline bool
has_prefix_nocase(const std::basic_string<C,T,A>& subject,
                  const std::basic_string<C,T,A>& prefix)
{
    return prefix.size() <= subject.size() &&
        std::equal(prefix.begin(), prefix.end(), subject.begin(),
            [](C a, C b) { return ascii_lower(a) == ascii_lower(b); });
}


/*************************************************************************//**
 *
 * @brief returns true, if the 'postfix' argument
 *        is a postfix of the 'subject' argument
 *
 *****************************************************************************/
template<class C, class T, class A>
inline bool
has_postfix(const std::basic_string<C,T,A>& subject,
            const std::basic_string<C,T,A>& postfix)
{
    if(postfix.size() > subject.size()) return false;
    return subject.compare(subject.size() - postfix.size(),
                           postfix.size(), postfix) == 0;
}



/*************************************************************************//**
*
* @brief   returns longest common prefix of several
*          sequential random access containers
*
* @details InputRange require begin and end (member functions or overloads)
*          the elements of InputRange require a size() member
*
*****************************************************************************/
template<class InputRange>
auto
longest_common_prefix(const InputRange& strs)
    -> typename std::decay<decltype(*begin(strs))>::type
{
    static_assert(traits::is_input_range<InputRange>(),
        "parameter must satisfy the InputRange concept");

    static_assert(traits::has_size_getter<
        typename std::decay<decltype(*begin(strs))>::type>(),
        "elements of input range must have a ::size() member function");

    using std::begin;
    using std::end;

    using item_t = typename std::decay<decltype(*begin(strs))>::type;
    using str_size_t = typename std::decay<decltype(begin(strs)->size())>::type;

    const auto n = size_t(distance(begin(strs), end(strs)));
    if(n < 1) return item_t("");
    if(n == 1) return *begin(strs);

    //length of shortest string
    auto m = std::min_element(begin(strs), end(strs),
                [](const item_t& a, const item_t& b) {
                    return a.size() < b.size(); })->size();

    //check each character until we find a mismatch
    for(str_size_t i = 0; i < m; ++i) {
        for(str_size_t j = 1; j < n; ++j) {
            if(strs[j][i] != strs[j-1][i])
                return strs[0].substr(0, i);
        }
    }
    return strs[0].substr(0, m);
}



/*************************************************************************//**
 *
 * @brief  returns longest substring range that could be found in 'arg'
 *
 * @param  arg         string to be searched in
 * @param  substrings  range of candidate substrings
 *
 *****************************************************************************/
template<class C, class T, class A, class InputRange>
subrange
longest_substring_match(const std::basic_string<C,T,A>& arg,
                        const InputRange& substrings)
{
    using string_t = std::basic_string<C,T,A>;

    static_assert(traits::is_input_range<InputRange>(),
        "parameter must satisfy the InputRange concept");

    static_assert(std::is_same<string_t,
        typename std::decay<decltype(*begin(substrings))>::type>(),
        "substrings must have same type as 'arg'");

    auto i = string_t::npos;
    typename string_t::size_type n = 0;
    for(const auto& s : substrings) {
        auto j = arg.find(s);
        if(j != string_t::npos && s.size() > n) {
            i = j;
            n = s.size();
        }
    }
    return subrange{i,n};
}



/*************************************************************************//**
 *
 * @brief  returns longest prefix range that could be found in 'arg'
 *
 * @param  arg       string to be searched in
 * @param  prefixes  range of candidate prefix strings
 *
 *****************************************************************************/
template<class C, class T, class A, class InputRange>
subrange
longest_prefix_match(const std::basic_string<C,T,A>& arg,
                     const InputRange& prefixes)
{
    using string_t = std::basic_string<C,T,A>;
    using s_size_t = typename string_t::size_type;

    static_assert(traits::is_input_range<InputRange>(),
        "parameter must satisfy the InputRange concept");

    static_assert(std::is_same<string_t,
        typename std::decay<decltype(*begin(prefixes))>::type>(),
        "prefixes must have same type as 'arg'");

    auto i = string_t::npos;
    auto n = s_size_t(0);
    for(const auto& s : prefixes) {
        auto j = arg.find(s);
        if(j == 0 && s.size() > n) {
            i = 0;
            n = s.size();
        }
    }
    return subrange{i,n};
}



/*************************************************************************//**
 *
 * @brief returns the first occurrence of 'query' within 'subject'
 *
 *****************************************************************************/
template<class C, class T, class A>
inline subrange
substring_match(const std::basic_string<C,T,A>& subject,
                const std::basic_string<C,T,A>& query)
{
    if(subject.empty() && query.empty()) return subrange(0,0);
    if(subject.empty() || query.empty()) return subrange{};
    auto i = subject.find(query);
    if(i == std::basic_string<C,T,A>::npos) return subrange{};
    return subrange{i,query.size()};
}



/*************************************************************************//**
 *
 * @brief returns length of digit sequence that starts at position 'i';
 *        single separators between digits are allowed
 *
 *****************************************************************************/
template<class C, class T, class A>
typename std::basic_string<C,T,A>::size_type
digits_length(const std::basic_string<C,T,A>& s,
              typename std::basic_string<C,T,A>::size_type i,
              C digitSeparator)
{
    const auto is_digit = [&](typename std::basic_string<C,T,A>::size_type k) {
        return k < s.size() && s[k] >= C('0') && s[k] <= C('9');
    };

    auto j = i;
    while(is_digit(j) ||
          (j > i && j < s.size() && s[j] == digitSeparator && is_digit(j+1)))
    {
        ++j;
    }
    return j - i;
}



/*************************************************************************//**
 *
 * @brief returns first substring match (pos,len) within the input string
 *        that represents a number
 *        (with at maximum one decimal point and digit separators)
 *
 *****************************************************************************/
template<class C, class T, class A>
subrange
first_number_match(std::basic_string<C,T,A> s,
                   C digitSeparator = C(','),
                   C decimalPoint = C('.'),
                   C exponential = C('e'))
{
    using size_type = typename std::basic_string<C,T,A>::size_type;

    const auto is_sign = [&](size_type k) {
        return k < s.size() && (s[k] == C('+') || s[k] == C('-'));
    };
    const auto lower = [](C c) {
        return std::tolower(static_cast<unsigned char>(c));
    };

    for(size_type i = 0; i < s.size(); ++i) {
        auto j = i;
        if(is_sign(j)) ++j;

        const auto whole = digits_length(s, j, digitSeparator);
        j += whole;

        size_type fraction = 0;
        if(j < s.size() && s[j] == decimalPoint) {
            fraction = digits_length(s, j+1, digitSeparator);
            if(whole > 0 || fraction > 0) j += 1 + fraction;
        }

        //at least one digit is required
        if(whole < 1 && fraction < 1) continue;

        if(j < s.size() && lower(s[j]) == lower(exponential)) {
            const auto k = is_sign(j+1) ? j+2 : j+1;
            const auto exponent = digits_length(s, k, digitSeparator);
            if(exponent > 0) j = k + exponent;
        }
        return subrange{i,j-i};
    }

    return subrange{};
}



/*************************************************************************//**
 *
 * @brief returns first substring match (pos,len)
 *        that represents an integer (with optional digit separators)
 *
 *****************************************************************************/
template<class C, class T, class A>
subrange
first_integer_match(std::basic_string<C,T,A> s,
                    C digitSeparator = C(','))
{
    using size_type = typename std::basic_string<C,T,A>::size_type;

    for(size_type i = 0; i < s.size(); ++i) {
        const size_type sign = (s[i] == C('+') || s[i] == C('-')) ? 1 : 0;
        const auto digits = digits_length(s, i + sign, digitSeparator);
        if(digits > 0) return subrange{i, sign + digits};
    }

    return subrange{};
}



/*************************************************************************//**
 *
 * @brief returns true if candidate string represents a number
 *
 *****************************************************************************/
template<class C, class T, class A>
bool represents_number(const std::basic_string<C,T,A>& candidate,
                   C digitSeparator = C(','),
                   C decimalPoint = C('.'),
                   C exponential = C('e'))
{
    const auto match = str::first_number_match(candidate, digitSeparator,
                                               decimalPoint, exponential);

    return (match && match.length() == candidate.size());
}



/*************************************************************************//**
 *
 * @brief returns true if candidate string represents an integer
 *
 *****************************************************************************/
template<class C, class T, class A>
bool represents_integer(const std::basic_string<C,T,A>& candidate,
                        C digitSeparator = C(','))
{
    const auto match = str::first_integer_match(candidate, digitSeparator);
    return (match && match.length() == candidate.size());
}



/*************************************************************************//**
 *
 * @brief sets a value from a string
 *
 *****************************************************************************/
template <class Value>
void set_from_string (Value& val, const char* s) noexcept
{
    val = detail::make<Value>::from(s);
}

template <class Value>
void set_from_string (Value& val, const arg_string& s) noexcept
{
    set_from_string(val, s.data());
}

#ifdef CLIPP_HAS_STD_OPTIONAL

template <class Value>
void set_from_string (std::optional<Value>& val, const char* s) noexcept
{
    val = detail::make<Value>::from(s);
}

template <class Value>
void set_from_string (std::optional<Value>& val, const arg_string& s) noexcept
{
    set_from_string(val, s.data());
}

#endif

} // namespace str






/*************************************************************************//**
 *
 * @brief makes function object with a const char* parameter
 *        that assigns a value to a ref-captured object
 *
 *****************************************************************************/
template<class T, class V>
inline detail::assign_value<T,V>
set(T& target, V value) {
    return detail::assign_value<T,V>{target, std::move(value)};
}



/*************************************************************************//**
 *
 * @brief makes parameter-less function object
 *        that assigns value(s) to a ref-captured object;
 *        value(s) are obtained by converting the const char* argument to
 *        the captured object types;
 *        bools are always set to true if the argument is not nullptr
 *
 *****************************************************************************/
template<class T>
inline detail::map_arg_to<T>
set(T& target) {
    return detail::map_arg_to<T>{target};
}



/*************************************************************************//**
 *
 * @brief makes function object that sets a bool to true
 *
 *****************************************************************************/
inline detail::assign_value<bool>
set(bool& target) {
    return detail::assign_value<bool>{target,true};
}

/*************************************************************************//**
 *
 * @brief makes function object that sets a bool to false
 *
 *****************************************************************************/
inline detail::assign_value<bool>
unset(bool& target) {
    return detail::assign_value<bool>{target,false};
}

/*************************************************************************//**
 *
 * @brief makes function object that flips the value of a ref-captured bool
 *
 *****************************************************************************/
inline detail::flip_bool
flip(bool& b) {
    return detail::flip_bool(b);
}





/*************************************************************************//**
 *
 * @brief makes function object that increments using operator ++
 *
 *****************************************************************************/
template<class T>
inline detail::increment<T>
increment(T& target) {
    return detail::increment<T>{target};
}

/*************************************************************************//**
 *
 * @brief makes function object that increments by a fixed amount using operator +=
 *
 *****************************************************************************/
template<class T>
inline detail::increment_by<T>
increment(T& target, T by) {
    return detail::increment_by<T>{target, std::move(by)};
}

/*************************************************************************//**
 *
 * @brief makes function object that decrements using operator --
 *
 *****************************************************************************/
template<class T>
inline detail::decrement<T>
decrement(T& target) {
    return detail::decrement<T>{target};
}






/*************************************************************************//**
 *
 * @brief helpers (NOT FOR DIRECT USE IN CLIENT CODE!)
 *
 *****************************************************************************/
namespace detail {


/*************************************************************************//**
 *
 * @brief mixin that provides action definition and execution
 *
 *****************************************************************************/
template<class Derived>
class action_provider
{
private:
    //---------------------------------------------------------------
    using simple_action = std::function<void()>;
    using arg_action    = std::function<void(const char*)>;
    using index_action  = std::function<void(int)>;

    //-----------------------------------------------------
    class simple_action_adapter {
    public:
        simple_action_adapter() = default;
        simple_action_adapter(const simple_action& a): action_(a) {}
        simple_action_adapter(simple_action&& a): action_(std::move(a)) {}
        void operator() (const char*) const { action_(); }
        void operator() (int) const { action_(); }
    private:
        simple_action action_;
    };


public:
    //---------------------------------------------------------------
    /** @brief adds an action that has an operator() that is callable
     *         with a 'const char*' argument */
    Derived&
    call(arg_action a) {
        argActions_.push_back(std::move(a));
        return *static_cast<Derived*>(this);
    }

    /** @brief adds an action that has an operator()() */
    Derived&
    call(simple_action a) {
        argActions_.push_back(simple_action_adapter(std::move(a)));
        return *static_cast<Derived*>(this);
    }

    /** @brief adds an action that has an operator() that is callable
     *         with a 'const char*' argument */
    Derived& operator () (arg_action a)    { return call(std::move(a)); }

    /** @brief adds an action that has an operator()() */
    Derived& operator () (simple_action a) { return call(std::move(a)); }


    //---------------------------------------------------------------
    /** @brief adds an action that will set the value of 't' from
     *         a 'const char*' arg */
    template<class Target>
    Derived&
    set(Target& t) {
        static_assert(!std::is_pointer<Target>::value,
                      "parameter target type must not be a pointer");

        return call(clipp::set(t));
    }

    /** @brief adds an action that will set the value of 't' to 'v' */
    template<class Target, class Value>
    Derived&
    set(Target& t, Value&& v) {
        return call(clipp::set(t, std::forward<Value>(v)));
    }


    //---------------------------------------------------------------
    /** @brief adds an action that will be called if a parameter
     *         matches an argument for the 2nd, 3rd, 4th, ... time
     */
    Derived&
    if_repeated(simple_action a) {
        repeatActions_.push_back(simple_action_adapter{std::move(a)});
        return *static_cast<Derived*>(this);
    }
    /** @brief adds an action that will be called with the argument's
     *         index if a parameter matches an argument for
     *         the 2nd, 3rd, 4th, ... time
     */
    Derived&
    if_repeated(index_action a) {
        repeatActions_.push_back(std::move(a));
        return *static_cast<Derived*>(this);
    }


    //---------------------------------------------------------------
    /** @brief adds an action that will be called if a required parameter
     *         is missing
     */
    Derived&
    if_missing(simple_action a) {
        missingActions_.push_back(simple_action_adapter{std::move(a)});
        return *static_cast<Derived*>(this);
    }
    /** @brief adds an action that will be called if a required parameter
     *         is missing; the action will get called with the index of
     *         the command line argument where the missing event occurred first
     */
    Derived&
    if_missing(index_action a) {
        missingActions_.push_back(std::move(a));
        return *static_cast<Derived*>(this);
    }


    //---------------------------------------------------------------
    /** @brief adds an action that will be called if a parameter
     *         was matched, but was unreachable in the current scope
     */
    Derived&
    if_blocked(simple_action a) {
        blockedActions_.push_back(simple_action_adapter{std::move(a)});
        return *static_cast<Derived*>(this);
    }
    /** @brief adds an action that will be called if a parameter
     *         was matched, but was unreachable in the current scope;
     *         the action will be called with the index of
     *         the command line argument where the problem occurred
     */
    Derived&
    if_blocked(index_action a) {
        blockedActions_.push_back(std::move(a));
        return *static_cast<Derived*>(this);
    }


    //---------------------------------------------------------------
    /** @brief adds an action that will be called if a parameter match
     *         was in conflict with a different alternative parameter
     */
    Derived&
    if_conflicted(simple_action a) {
        conflictActions_.push_back(simple_action_adapter{std::move(a)});
        return *static_cast<Derived*>(this);
    }
    /** @brief adds an action that will be called if a parameter match
     *         was in conflict with a different alternative parameter;
     *         the action will be called with the index of
     *         the command line argument where the problem occurred
     */
    Derived&
    if_conflicted(index_action a) {
        conflictActions_.push_back(std::move(a));
        return *static_cast<Derived*>(this);
    }


    //---------------------------------------------------------------
    /** @brief adds targets = either objects whose values should be
     *         set by command line arguments or actions that should
     *         be called in case of a match */
    template<class T, class... Ts>
    Derived&
    target(T&& t, Ts&&... ts) {
        target(std::forward<T>(t));
        target(std::forward<Ts>(ts)...);
        return *static_cast<Derived*>(this);
    }

    /** @brief adds action that should be called in case of a match */
    template<class T, class = typename std::enable_if<
            !std::is_fundamental<typename std::decay<T>::type>() &&
            (traits::is_callable<T,void()>() ||
             traits::is_callable<T,void(const char*)>() )
        >::type>
    Derived&
    target(T&& t) {
        call(std::forward<T>(t));
        return *static_cast<Derived*>(this);
    }

    /** @brief adds object whose value should be set by command line arguments
     */
    template<class T, class = typename std::enable_if<
            std::is_fundamental<typename std::decay<T>::type>() ||
            (!traits::is_callable<T,void()>() &&
             !traits::is_callable<T,void(const char*)>() )
        >::type>
    Derived&
    target(T& t) {
        set(t);
        return *static_cast<Derived*>(this);
    }

    //TODO remove ugly empty param list overload
    Derived&
    target() {
        return *static_cast<Derived*>(this);
    }


    //---------------------------------------------------------------
    /** @brief adds target, see member function 'target' */
    template<class Target>
    inline friend Derived&
    operator << (Target&& t, Derived& p) {
        p.target(std::forward<Target>(t));
        return p;
    }
    /** @brief adds target, see member function 'target' */
    template<class Target>
    inline friend Derived&&
    operator << (Target&& t, Derived&& p) {
        p.target(std::forward<Target>(t));
        return std::move(p);
    }

    //-----------------------------------------------------
    /** @brief adds target, see member function 'target' */
    template<class Target>
    inline friend Derived&
    operator >> (Derived& p, Target&& t) {
        p.target(std::forward<Target>(t));
        return p;
    }
    /** @brief adds target, see member function 'target' */
    template<class Target>
    inline friend Derived&&
    operator >> (Derived&& p, Target&& t) {
        p.target(std::forward<Target>(t));
        return std::move(p);
    }


    //---------------------------------------------------------------
    /** @brief executes all argument actions */
    void execute_actions(const arg_string& arg) const {
        for(const auto& a : argActions_) a(arg.c_str());
    }

    /** @brief executes repeat actions */
    void notify_repeated(arg_index idx) const {
        for(const auto& a : repeatActions_) a(idx);
    }
    /** @brief executes missing error actions */
    void notify_missing(arg_index idx) const {
        for(const auto& a : missingActions_) a(idx);
    }
    /** @brief executes blocked error actions */
    void notify_blocked(arg_index idx) const {
        for(const auto& a : blockedActions_) a(idx);
    }
    /** @brief executes conflict error actions */
    void notify_conflict(arg_index idx) const {
        for(const auto& a : conflictActions_) a(idx);
    }

private:
    //---------------------------------------------------------------
    std::vector<arg_action> argActions_;
    std::vector<index_action> repeatActions_;
    std::vector<index_action> missingActions_;
    std::vector<index_action> blockedActions_;
    std::vector<index_action> conflictActions_;
};






/*************************************************************************//**
 *
 * @brief mixin that provides basic common settings of parameters and groups
 *
 *****************************************************************************/
template<class Derived>
class token
{
public:
    //---------------------------------------------------------------
    using doc_string = clipp::doc_string;


    //---------------------------------------------------------------
    /** @brief returns documentation string */
    const doc_string& doc() const noexcept {
        return doc_;
    }

    /** @brief sets documentations string */
    Derived& doc(const doc_string& txt) {
        doc_ = txt;
        return *static_cast<Derived*>(this);
    }

    /** @brief sets documentations string */
    Derived& doc(doc_string&& txt) {
        doc_ = std::move(txt);
        return *static_cast<Derived*>(this);
    }


    //---------------------------------------------------------------
    /** @brief returns if a group/parameter is repeatable */
    bool repeatable() const noexcept {
        return repeatable_;
    }

    /** @brief sets repeatability of group/parameter */
    Derived& repeatable(bool yes) noexcept {
        repeatable_ = yes;
        return *static_cast<Derived*>(this);
    }


    //---------------------------------------------------------------
    /** @brief returns if a group/parameter is blocking/positional */
    bool blocking() const noexcept {
        return blocking_;
    }

    /** @brief determines, if a group/parameter is blocking/positional */
    Derived& blocking(bool yes) noexcept {
        blocking_ = yes;
        return *static_cast<Derived*>(this);
    }


private:
    //---------------------------------------------------------------
    doc_string doc_;
    bool repeatable_ = false;
    bool blocking_ = false;
};




/*************************************************************************//**
 *
 * @brief sets documentation strings on a token
 *
 *****************************************************************************/
template<class T>
inline T&
operator % (doc_string docstr, token<T>& p)
{
    return p.doc(std::move(docstr));
}
//---------------------------------------------------------
template<class T>
inline T&&
operator % (doc_string docstr, token<T>&& p)
{
    return std::move(p.doc(std::move(docstr)));
}

//---------------------------------------------------------
template<class T>
inline T&
operator % (token<T>& p, doc_string docstr)
{
    return p.doc(std::move(docstr));
}
//---------------------------------------------------------
template<class T>
inline T&&
operator % (token<T>&& p, doc_string docstr)
{
    return std::move(p.doc(std::move(docstr)));
}




/*************************************************************************//**
 *
 * @brief sets documentation strings on a token
 *
 *****************************************************************************/
template<class T>
inline T&
doc(doc_string docstr, token<T>& p)
{
    return p.doc(std::move(docstr));
}
//---------------------------------------------------------
template<class T>
inline T&&
doc(doc_string docstr, token<T>&& p)
{
    return std::move(p.doc(std::move(docstr)));
}



} // namespace detail



/*************************************************************************//**
 *
 * @brief contains parameter matching functions and function classes
 *
 *****************************************************************************/
namespace match {


/*************************************************************************//**
 *
 * @brief predicate that is always true
 *
 *****************************************************************************/
inline bool
any(const arg_string&) { return true; }

/*************************************************************************//**
 *
 * @brief predicate that is always false
 *
 *****************************************************************************/
inline bool
none(const arg_string&) { return false; }



/*************************************************************************//**
 *
 * @brief predicate that returns true if the argument string is non-empty string
 *
 *****************************************************************************/
inline bool
nonempty(const arg_string& s) {
    return !s.empty();
}



/*************************************************************************//**
 *
 * @brief predicate that returns true if the argument is a non-empty
 *        string that consists only of alphanumeric characters
 *
 *****************************************************************************/
inline bool
alphanumeric(const arg_string& s) {
    if(s.empty()) return false;
    return std::all_of(s.begin(), s.end(),
        [](char c) { return std::isalnum(static_cast<unsigned char>(c)); });
}



/*************************************************************************//**
 *
 * @brief predicate that returns true if the argument is a non-empty
 *        string that consists only of alphabetic characters
 *
 *****************************************************************************/
inline bool
alphabetic(const arg_string& s) {
    if(s.empty()) return false;
    return std::all_of(s.begin(), s.end(),
        [](char c) { return std::isalpha(static_cast<unsigned char>(c)); });
}



/*************************************************************************//**
 *
 * @brief predicate that returns false if the argument string is
 *        equal to any string from the exclusion list
 *
 *****************************************************************************/
class none_of
{
public:
    none_of(arg_list strs):
        excluded_{std::move(strs)}
    {}

    template<class... Strings>
    none_of(arg_string str, Strings&&... strs):
        excluded_{std::move(str), std::forward<Strings>(strs)...}
    {}

    template<class... Strings>
    none_of(const char* str, Strings&&... strs):
        excluded_{arg_string(str), std::forward<Strings>(strs)...}
    {}

    bool operator () (const arg_string& arg) const {
        return (std::find(begin(excluded_), end(excluded_), arg)
                == end(excluded_));
    }

private:
    arg_list excluded_;
};



/*************************************************************************//**
 *
 * @brief predicate that returns the first substring match within the input
 *        string that represents a number
 *        (with at maximum one decimal point and digit separators)
 *
 *****************************************************************************/
class numbers
{
public:
    explicit
    numbers(char decimalPoint = '.',
            char digitSeparator = ' ',
            char exponentSeparator = 'e')
    :
        decpoint_{decimalPoint}, separator_{digitSeparator},
        exp_{exponentSeparator}
    {}

    subrange operator () (const arg_string& s) const {
        return str::first_number_match(s, separator_, decpoint_, exp_);
    }

private:
    char decpoint_;
    char separator_;
    char exp_;
};



/*************************************************************************//**
 *
 * @brief predicate that returns true if the input string represents an integer
 *        (with optional digit separators)
 *
 *****************************************************************************/
class integers {
public:
    explicit
    integers(char digitSeparator = ' '): separator_{digitSeparator} {}

    subrange operator () (const arg_string& s) const {
        return str::first_integer_match(s, separator_);
    }

private:
    char separator_;
};



/*************************************************************************//**
 *
 * @brief predicate that returns true if the input string represents
 *        a non-negative integer (with optional digit separators)
 *
 *****************************************************************************/
class positive_integers {
public:
    explicit
    positive_integers(char digitSeparator = ' '): separator_{digitSeparator} {}

    subrange operator () (const arg_string& s) const {
        auto match = str::first_integer_match(s, separator_);
        if(!match) return subrange{};
        if(s[match.at()] == '-') return subrange{};
        return match;
    }

private:
    char separator_;
};



/*************************************************************************//**
 *
 * @brief predicate that returns true if the input string
 *        contains a given substring
 *
 *****************************************************************************/
class substring
{
public:
    explicit
    substring(arg_string str): str_{std::move(str)} {}

    subrange operator () (const arg_string& s) const {
        return str::substring_match(s, str_);
    }

private:
    arg_string str_;
};



/*************************************************************************//**
 *
 * @brief predicate that returns true if the input string starts
 *        with a given prefix
 *
 *****************************************************************************/
class prefix {
public:
    explicit
    prefix(arg_string p): prefix_{std::move(p)} {}

    bool operator () (const arg_string& s) const {
        return s.find(prefix_) == 0;
    }

private:
    arg_string prefix_;
};



/*************************************************************************//**
 *
 * @brief predicate that returns true if the input string does not start
 *        with a given prefix
 *
 *****************************************************************************/
class prefix_not {
public:
    explicit
    prefix_not(arg_string p): prefix_{std::move(p)} {}

    bool operator () (const arg_string& s) const {
        return s.find(prefix_) != 0;
    }

private:
    arg_string prefix_;
};


/** @brief alias for prefix_not */
using noprefix = prefix_not;



/*************************************************************************//**
 *
 * @brief predicate that returns true if the length of the input string
 *        is wihtin a given interval
 *
 *****************************************************************************/
class length {
public:
    explicit
    length(std::size_t exact):
        min_{exact}, max_{exact}
    {}

    explicit
    length(std::size_t min, std::size_t max):
        min_{min}, max_{max}
    {}

    bool operator () (const arg_string& s) const {
        return s.size() >= min_ && s.size() <= max_;
    }

private:
    std::size_t min_;
    std::size_t max_;
};


/*************************************************************************//**
 *
 * @brief makes function object that returns true if the input string has a
 *        given minimum length
 *
 *****************************************************************************/
inline length min_length(std::size_t min)
{
    return length{min, arg_string::npos-1};
}

/*************************************************************************//**
 *
 * @brief makes function object that returns true if the input string is
 *        not longer than a given maximum length
 *
 *****************************************************************************/
inline length max_length(std::size_t max)
{
    return length{0, max};
}


} // namespace match





/*************************************************************************//**
 *
 * @brief command line parameter that can match one or many arguments.
 *
 *****************************************************************************/
class parameter :
    public detail::token<parameter>,
    public detail::action_provider<parameter>
{
    /** @brief adapts a 'match_predicate' to the 'match_function' interface */
    class predicate_adapter {
    public:
        explicit
        predicate_adapter(match_predicate pred): match_{std::move(pred)} {}

        subrange operator () (const arg_string& arg) const {
            return match_(arg) ? subrange{0,arg.size()} : subrange{};
        }

    private:
        match_predicate match_;
    };

public:
    //---------------------------------------------------------------
    /** @brief makes default parameter, that will match nothing */
    parameter():
        flags_{},
        matcher_{predicate_adapter{match::none}},
        label_{}, required_{false}, greedy_{false}
    {}

    /** @brief makes "flag" parameter */
    template<class... Strings>
    explicit
    parameter(arg_string str, Strings&&... strs):
        flags_{},
        matcher_{predicate_adapter{match::none}},
        label_{}, required_{false}, greedy_{false}
    {
        add_flags(std::move(str), std::forward<Strings>(strs)...);
    }

    /** @brief makes "flag" parameter from range of strings */
    explicit
    parameter(const arg_list& flaglist):
        flags_{},
        matcher_{predicate_adapter{match::none}},
        label_{}, required_{false}, greedy_{false}
    {
        add_flags(flaglist);
    }

    //-----------------------------------------------------
    /** @brief makes "value" parameter with custom match predicate
     *         (= yes/no matcher)
     */
    explicit
    parameter(match_predicate filter):
        flags_{},
        matcher_{predicate_adapter{std::move(filter)}},
        label_{}, required_{false}, greedy_{false}
    {}

    /** @brief makes "value" parameter with custom match function
     *         (= partial matcher)
     */
    explicit
    parameter(match_function filter):
        flags_{},
        matcher_{std::move(filter)},
        label_{}, required_{false}, greedy_{false}
    {}


    //---------------------------------------------------------------
    /** @brief returns if a parameter is required */
    bool
    required() const noexcept {
        return required_;
    }

    /** @brief determines if a parameter is required */
    parameter&
    required(bool yes) noexcept {
        required_ = yes;
        return *this;
    }


    //---------------------------------------------------------------
    /** @brief returns if a parameter should match greedily */
    bool
    greedy() const noexcept {
        return greedy_;
    }

    /** @brief determines if a parameter should match greedily */
    parameter&
    greedy(bool yes) noexcept {
        greedy_ = yes;
        return *this;
    }


    //---------------------------------------------------------------
    /** @brief returns if flags are matched case-insensitively */
    bool
    nocase() const noexcept {
        return nocase_;
    }

    /** @brief determines if the case of ASCII letters is ignored when
     *         matching flags; has no effect on value parameters
     */
    parameter&
    nocase(bool yes) noexcept {
        nocase_ = yes;
        return *this;
    }


    //---------------------------------------------------------------
    /** @brief returns the minimum number of arguments that have to match,
     *         if there is any match at all */
    int
    repeat_min() const noexcept {
        return repeatable() ? minRepeat_ : 1;
    }

    /** @brief returns the maximum number of arguments that can match */
    int
    repeat_max() const noexcept {
        return repeatable() ? maxRepeat_ : (std::min)(maxRepeat_, 1);
    }

    /** @brief returns true, if there is no upper limit for the number of
     *         arguments that can match */
    bool
    repeat_unlimited() const noexcept {
        return repeat_max() == (std::numeric_limits<int>::max)();
    }

    /** @brief determines the exact number of arguments that have to match;
     *         an optional parameter can still be left out entirely */
    parameter&
    repeat(int n) noexcept {
        return repeat(n, n);
    }

    /** @brief determines how many arguments have to match at least and
     *         can match at most;
     *         an optional parameter can still be left out entirely;
     *         a minimum of 0 makes the parameter optional */
    parameter&
    repeat(int min, int max) noexcept {
        if(min > max) std::swap(min, max);
        if(min < 1) required_ = false;
        minRepeat_ = min < 1 ? 1 : min;
        maxRepeat_ = max < 0 ? 0 : max;
        repeatable(max > 1);
        return *this;
    }


    //---------------------------------------------------------------
    /** @brief returns parameter label;
     *         will be used for documentation, if flags are empty
     */
    const doc_string&
    label() const {
        return label_;
    }

    /** @brief sets parameter label;
     *         will be used for documentation, if flags are empty
     */
    parameter&
    label(const doc_string& lbl) {
        label_ = lbl;
        return *this;
    }

    /** @brief sets parameter label;
     *         will be used for documentation, if flags are empty
     */
    parameter&
    label(doc_string&& lbl) {
        label_ = std::move(lbl);
        return *this;
    }


    //---------------------------------------------------------------
    /** @brief returns either longest matching prefix of 'arg' in any
     *         of the flags or the result of the custom match operation
     */
    subrange
    match(const arg_string& arg) const
    {
        if(flags_.empty()) {
            return matcher_(arg);
        }
        else {
            //empty flags are not allowed
            if(arg.empty()) return subrange{};

            if(nocase_) return longest_prefix_match_nocase(arg);

            if(std::find(flags_.begin(), flags_.end(), arg) != flags_.end()) {
                return subrange{0,arg.size()};
            }
            return str::longest_prefix_match(arg, flags_);
        }
    }


    //---------------------------------------------------------------
    /** @brief access range of flag strings */
    const arg_list&
    flags() const noexcept {
        return flags_;
    }

    /** @brief access custom match operation */
    const match_function&
    matcher() const noexcept {
        return matcher_;
    }


    //---------------------------------------------------------------
    /** @brief prepend prefix to each flag */
    inline friend parameter&
    with_prefix(const arg_string& prefix, parameter& p)
    {
        if(prefix.empty() || p.flags().empty()) return p;

        for(auto& f : p.flags_) {
            if(f.find(prefix) != 0) f.insert(0, prefix);
        }
        return p;
    }


    /** @brief prepend prefix to each flag
     */
    inline friend parameter&
    with_prefixes_short_long(
        const arg_string& shortpfx, const arg_string& longpfx,
        parameter& p)
    {
        if(shortpfx.empty() && longpfx.empty()) return p;
        if(p.flags().empty()) return p;

        for(auto& f : p.flags_) {
            if(f.size() == 1) {
                if(f.find(shortpfx) != 0) f.insert(0, shortpfx);
            } else {
                if(f.find(longpfx) != 0) f.insert(0, longpfx);
            }
        }
        return p;
    }


    //---------------------------------------------------------------
    /** @brief append suffix to each flag */
    inline friend parameter&
    with_suffix(const arg_string& suffix, parameter& p)
    {
        if(suffix.empty() || p.flags().empty()) return p;

        for(auto& f : p.flags_) {
            if(!str::has_postfix(f, suffix)) {
                f.insert(f.end(), suffix.begin(), suffix.end());
            }
        }
        return p;
    }


    /** @brief append suffix to each flag
     */
    inline friend parameter&
    with_suffixes_short_long(
        const arg_string& shortsfx, const arg_string& longsfx,
        parameter& p)
    {
        if(shortsfx.empty() && longsfx.empty()) return p;
        if(p.flags().empty()) return p;

        for(auto& f : p.flags_) {
            if(f.size() == 1) {
                if(!str::has_postfix(f, shortsfx)) {
                    f.insert(f.end(), shortsfx.begin(), shortsfx.end());
                }
            } else {
                if(!str::has_postfix(f, longsfx)) {
                    f.insert(f.end(), longsfx.begin(), longsfx.end());
                }
            }
        }
        return p;
    }

private:
    //---------------------------------------------------------------
    subrange longest_prefix_match_nocase(const arg_string& arg) const
    {
        arg_string::size_type n = 0;
        for(const auto& f : flags_) {
            if(f.size() > n && str::has_prefix_nocase(arg, f)) n = f.size();
        }
        return n > 0 ? subrange{0,n} : subrange{};
    }

    //---------------------------------------------------------------
    void add_flags(arg_string str) {
        //empty flags are not allowed
        str::remove_ws(str);
        if(!str.empty()) flags_.push_back(std::move(str));
    }

    //---------------------------------------------------------------
    void add_flags(const arg_list& strs) {
        if(strs.empty()) return;
        flags_.reserve(flags_.size() + strs.size());
        for(const auto& s : strs) add_flags(s);
    }

    template<class String1, class String2, class... Strings>
    void
    add_flags(String1&& s1, String2&& s2, Strings&&... ss) {
        flags_.reserve(2 + sizeof...(ss));
        add_flags(std::forward<String1>(s1));
        add_flags(std::forward<String2>(s2), std::forward<Strings>(ss)...);
    }

    arg_list flags_;
    match_function matcher_;
    doc_string label_;
    int minRepeat_ = 1;
    int maxRepeat_ = (std::numeric_limits<int>::max)();
    bool required_ = false;
    bool greedy_ = false;
    bool nocase_ = false;
};




/*************************************************************************//**
 *
 * @brief helpers (NOT FOR DIRECT USE IN CLIENT CODE!)
 *        no interface guarantees; might be changed or removed in the future
 *
 *****************************************************************************/
namespace detail {

/** @brief exact number or range (min,max) of matching arguments */
struct repeat_range
{
    explicit repeat_range(int n) noexcept : min{n}, max{n} {}

    template<std::size_t n>
    explicit repeat_range(const int (&range)[n]) noexcept :
        min{range[0]}, max{range[n-1]}
    {
        static_assert(n == 2, "range must have the form {min,max}");
    }

    int min;
    int max;
};

inline parameter
with_count(repeat_range count, parameter p)
{
    return p.repeat(count.min, count.max);
}

} // namespace detail



/*************************************************************************//**
 *
 * @brief makes required, blocking exact match parameter
 *
 *****************************************************************************/
template<class String, class... Strings>
inline parameter
command(String&& flag, Strings&&... flags)
{
    return parameter{std::forward<String>(flag), std::forward<Strings>(flags)...}
        .required(true).blocking(true).repeatable(false);
}



/*************************************************************************//**
 *
 * @brief makes required non-blocking exact match parameter
 *
 *****************************************************************************/
template<class String, class... Strings>
inline parameter
required(String&& flag, Strings&&... flags)
{
    return parameter{std::forward<String>(flag), std::forward<Strings>(flags)...}
        .required(true).blocking(false).repeatable(false);
}



/*************************************************************************//**
 *
 * @brief makes optional, non-blocking exact match parameter
 *
 *****************************************************************************/
template<class String, class... Strings>
inline parameter
option(String&& flag, Strings&&... flags)
{
    return parameter{std::forward<String>(flag), std::forward<Strings>(flags)...}
        .required(false).blocking(false).repeatable(false);
}



/*************************************************************************//**
 *
 * @brief makes required, blocking value parameter;
 *        matches any non-empty string
 *
 *****************************************************************************/
template<class... Targets>
inline parameter
value(const doc_string& label, Targets&&... tgts)
{
    return parameter{match::nonempty}
        .label(label)
        .target(std::forward<Targets>(tgts)...)
        .required(true).blocking(true).repeatable(false);
}

template<class Filter, class... Targets, class = typename std::enable_if<
    traits::is_callable<Filter,bool(const char*)>::value ||
    traits::is_callable<Filter,subrange(const char*)>::value>::type>
inline parameter
value(Filter&& filter, doc_string label, Targets&&... tgts)
{
    return parameter{std::forward<Filter>(filter)}
        .label(label)
        .target(std::forward<Targets>(tgts)...)
        .required(true).blocking(true).repeatable(false);
}

/** @brief {2,5} must not be mistaken for a label; use 'values' instead */
template<std::size_t n, class... Args>
parameter value(const int (&range)[n], Args&&... args) = delete;



/*************************************************************************//**
 *
 * @brief makes required, blocking, repeatable value parameter;
 *        matches any non-empty string
 *
 *****************************************************************************/
template<class... Targets>
inline parameter
values(const doc_string& label, Targets&&... tgts)
{
    return parameter{match::nonempty}
        .label(label)
        .target(std::forward<Targets>(tgts)...)
        .required(true).blocking(true).repeatable(true);
}

template<class Filter, class... Targets, class = typename std::enable_if<
    traits::is_callable<Filter,bool(const char*)>::value ||
    traits::is_callable<Filter,subrange(const char*)>::value>::type>
inline parameter
values(Filter&& filter, doc_string label, Targets&&... tgts)
{
    return parameter{std::forward<Filter>(filter)}
        .label(label)
        .target(std::forward<Targets>(tgts)...)
        .required(true).blocking(true).repeatable(true);
}

/** @brief limits number of matches: values(3, "label", ...) = exactly 3 */
template<class Int, class Arg, class... Args, class = typename std::enable_if<
    std::is_integral<Int>::value &&
    !std::is_arithmetic<typename std::decay<Arg>::type>::value>::type>
inline parameter
values(Int count, Arg&& arg, Args&&... args)
{
    return detail::with_count(detail::repeat_range{int(count)},
        values(std::forward<Arg>(arg), std::forward<Args>(args)...));
}

/** @brief limits number of matches: values({2,5}, "label", ...) = 2 to 5 */
template<std::size_t n, class... Args>
inline parameter
values(const int (&range)[n], Args&&... args)
{
    return detail::with_count(detail::repeat_range{range},
        values(std::forward<Args>(args)...));
}



/*************************************************************************//**
 *
 * @brief makes optional, blocking value parameter;
 *        matches any non-empty string
 *
 *****************************************************************************/
template<class... Targets>
inline parameter
opt_value(const doc_string& label, Targets&&... tgts)
{
    return parameter{match::nonempty}
        .label(label)
        .target(std::forward<Targets>(tgts)...)
        .required(false).blocking(true).repeatable(false);
}

template<class Filter, class... Targets, class = typename std::enable_if<
    traits::is_callable<Filter,bool(const char*)>::value ||
    traits::is_callable<Filter,subrange(const char*)>::value>::type>
inline parameter
opt_value(Filter&& filter, doc_string label, Targets&&... tgts)
{
    return parameter{std::forward<Filter>(filter)}
        .label(label)
        .target(std::forward<Targets>(tgts)...)
        .required(false).blocking(true).repeatable(false);
}

/** @brief {2,5} must not be mistaken for a label; use 'opt_values' instead */
template<std::size_t n, class... Args>
parameter opt_value(const int (&range)[n], Args&&... args) = delete;



/*************************************************************************//**
 *
 * @brief makes optional, blocking, repeatable value parameter;
 *        matches any non-empty string
 *
 *****************************************************************************/
template<class... Targets>
inline parameter
opt_values(const doc_string& label, Targets&&... tgts)
{
    return parameter{match::nonempty}
        .label(label)
        .target(std::forward<Targets>(tgts)...)
        .required(false).blocking(true).repeatable(true);
}

template<class Filter, class... Targets, class = typename std::enable_if<
    traits::is_callable<Filter,bool(const char*)>::value ||
    traits::is_callable<Filter,subrange(const char*)>::value>::type>
inline parameter
opt_values(Filter&& filter, doc_string label, Targets&&... tgts)
{
    return parameter{std::forward<Filter>(filter)}
        .label(label)
        .target(std::forward<Targets>(tgts)...)
        .required(false).blocking(true).repeatable(true);
}

/** @brief limits number of matches: opt_values(3, "label", ...) = none or exactly 3 */
template<class Int, class Arg, class... Args, class = typename std::enable_if<
    std::is_integral<Int>::value &&
    !std::is_arithmetic<typename std::decay<Arg>::type>::value>::type>
inline parameter
opt_values(Int count, Arg&& arg, Args&&... args)
{
    return detail::with_count(detail::repeat_range{int(count)},
        opt_values(std::forward<Arg>(arg), std::forward<Args>(args)...));
}

/** @brief limits number of matches: opt_values({2,5}, "label", ...) = none or 2 to 5 */
template<std::size_t n, class... Args>
inline parameter
opt_values(const int (&range)[n], Args&&... args)
{
    return detail::with_count(detail::repeat_range{range},
        opt_values(std::forward<Args>(args)...));
}



/*************************************************************************//**
 *
 * @brief makes required, blocking value parameter;
 *        matches any string consisting of alphanumeric characters
 *
 *****************************************************************************/
template<class... Targets>
inline parameter
word(const doc_string& label, Targets&&... tgts)
{
    return parameter{match::alphanumeric}
        .label(label)
        .target(std::forward<Targets>(tgts)...)
        .required(true).blocking(true).repeatable(false);
}

/** @brief {2,5} must not be mistaken for a label; use 'words' instead */
template<std::size_t n, class... Args>
parameter word(const int (&range)[n], Args&&... args) = delete;



/*************************************************************************//**
 *
 * @brief makes required, blocking, repeatable value parameter;
 *        matches any string consisting of alphanumeric characters
 *
 *****************************************************************************/
template<class... Targets>
inline parameter
words(const doc_string& label, Targets&&... tgts)
{
    return parameter{match::alphanumeric}
        .label(label)
        .target(std::forward<Targets>(tgts)...)
        .required(true).blocking(true).repeatable(true);
}

/** @brief limits number of matches: words(3, "label", ...) = exactly 3 */
template<class Int, class Arg, class... Args, class = typename std::enable_if<
    std::is_integral<Int>::value &&
    !std::is_arithmetic<typename std::decay<Arg>::type>::value>::type>
inline parameter
words(Int count, Arg&& arg, Args&&... args)
{
    return detail::with_count(detail::repeat_range{int(count)},
        words(std::forward<Arg>(arg), std::forward<Args>(args)...));
}

/** @brief limits number of matches: words({2,5}, "label", ...) = 2 to 5 */
template<std::size_t n, class... Args>
inline parameter
words(const int (&range)[n], Args&&... args)
{
    return detail::with_count(detail::repeat_range{range},
        words(std::forward<Args>(args)...));
}



/*************************************************************************//**
 *
 * @brief makes optional, blocking value parameter;
 *        matches any string consisting of alphanumeric characters
 *
 *****************************************************************************/
template<class... Targets>
inline parameter
opt_word(const doc_string& label, Targets&&... tgts)
{
    return parameter{match::alphanumeric}
        .label(label)
        .target(std::forward<Targets>(tgts)...)
        .required(false).blocking(true).repeatable(false);
}

/** @brief {2,5} must not be mistaken for a label; use 'opt_words' instead */
template<std::size_t n, class... Args>
parameter opt_word(const int (&range)[n], Args&&... args) = delete;



/*************************************************************************//**
 *
 * @brief makes optional, blocking, repeatable value parameter;
 *        matches any string consisting of alphanumeric characters
 *
 *****************************************************************************/
template<class... Targets>
inline parameter
opt_words(const doc_string& label, Targets&&... tgts)
{
    return parameter{match::alphanumeric}
        .label(label)
        .target(std::forward<Targets>(tgts)...)
        .required(false).blocking(true).repeatable(true);
}

/** @brief limits number of matches: opt_words(3, "label", ...) = none or exactly 3 */
template<class Int, class Arg, class... Args, class = typename std::enable_if<
    std::is_integral<Int>::value &&
    !std::is_arithmetic<typename std::decay<Arg>::type>::value>::type>
inline parameter
opt_words(Int count, Arg&& arg, Args&&... args)
{
    return detail::with_count(detail::repeat_range{int(count)},
        opt_words(std::forward<Arg>(arg), std::forward<Args>(args)...));
}

/** @brief limits number of matches: opt_words({2,5}, "label", ...) = none or 2 to 5 */
template<std::size_t n, class... Args>
inline parameter
opt_words(const int (&range)[n], Args&&... args)
{
    return detail::with_count(detail::repeat_range{range},
        opt_words(std::forward<Args>(args)...));
}



/*************************************************************************//**
 *
 * @brief makes required, blocking value parameter;
 *        matches any string that represents a number
 *
 *****************************************************************************/
template<class... Targets>
inline parameter
number(const doc_string& label, Targets&&... tgts)
{
    return parameter{match::numbers{}}
        .label(label)
        .target(std::forward<Targets>(tgts)...)
        .required(true).blocking(true).repeatable(false);
}

/** @brief {2,5} must not be mistaken for a label; use 'numbers' instead */
template<std::size_t n, class... Args>
parameter number(const int (&range)[n], Args&&... args) = delete;



/*************************************************************************//**
 *
 * @brief makes required, blocking, repeatable value parameter;
 *        matches any string that represents a number
 *
 *****************************************************************************/
template<class... Targets>
inline parameter
numbers(const doc_string& label, Targets&&... tgts)
{
    return parameter{match::numbers{}}
        .label(label)
        .target(std::forward<Targets>(tgts)...)
        .required(true).blocking(true).repeatable(true);
}

/** @brief limits number of matches: numbers(3, "label", ...) = exactly 3 */
template<class Int, class Arg, class... Args, class = typename std::enable_if<
    std::is_integral<Int>::value &&
    !std::is_arithmetic<typename std::decay<Arg>::type>::value>::type>
inline parameter
numbers(Int count, Arg&& arg, Args&&... args)
{
    return detail::with_count(detail::repeat_range{int(count)},
        numbers(std::forward<Arg>(arg), std::forward<Args>(args)...));
}

/** @brief limits number of matches: numbers({2,5}, "label", ...) = 2 to 5 */
template<std::size_t n, class... Args>
inline parameter
numbers(const int (&range)[n], Args&&... args)
{
    return detail::with_count(detail::repeat_range{range},
        numbers(std::forward<Args>(args)...));
}



/*************************************************************************//**
 *
 * @brief makes optional, blocking value parameter;
 *        matches any string that represents a number
 *
 *****************************************************************************/
template<class... Targets>
inline parameter
opt_number(const doc_string& label, Targets&&... tgts)
{
    return parameter{match::numbers{}}
        .label(label)
        .target(std::forward<Targets>(tgts)...)
        .required(false).blocking(true).repeatable(false);
}

/** @brief {2,5} must not be mistaken for a label; use 'opt_numbers' instead */
template<std::size_t n, class... Args>
parameter opt_number(const int (&range)[n], Args&&... args) = delete;



/*************************************************************************//**
 *
 * @brief makes optional, blocking, repeatable value parameter;
 *        matches any string that represents a number
 *
 *****************************************************************************/
template<class... Targets>
inline parameter
opt_numbers(const doc_string& label, Targets&&... tgts)
{
    return parameter{match::numbers{}}
        .label(label)
        .target(std::forward<Targets>(tgts)...)
        .required(false).blocking(true).repeatable(true);
}

/** @brief limits number of matches: opt_numbers(3, "label", ...) = none or exactly 3 */
template<class Int, class Arg, class... Args, class = typename std::enable_if<
    std::is_integral<Int>::value &&
    !std::is_arithmetic<typename std::decay<Arg>::type>::value>::type>
inline parameter
opt_numbers(Int count, Arg&& arg, Args&&... args)
{
    return detail::with_count(detail::repeat_range{int(count)},
        opt_numbers(std::forward<Arg>(arg), std::forward<Args>(args)...));
}

/** @brief limits number of matches: opt_numbers({2,5}, "label", ...) = none or 2 to 5 */
template<std::size_t n, class... Args>
inline parameter
opt_numbers(const int (&range)[n], Args&&... args)
{
    return detail::with_count(detail::repeat_range{range},
        opt_numbers(std::forward<Args>(args)...));
}



/*************************************************************************//**
 *
 * @brief makes required, blocking value parameter;
 *        matches any string that represents an integer
 *
 *****************************************************************************/
template<class... Targets>
inline parameter
integer(const doc_string& label, Targets&&... tgts)
{
    return parameter{match::integers{}}
        .label(label)
        .target(std::forward<Targets>(tgts)...)
        .required(true).blocking(true).repeatable(false);
}

/** @brief {2,5} must not be mistaken for a label; use 'integers' instead */
template<std::size_t n, class... Args>
parameter integer(const int (&range)[n], Args&&... args) = delete;



/*************************************************************************//**
 *
 * @brief makes required, blocking, repeatable value parameter;
 *        matches any string that represents an integer
 *
 *****************************************************************************/
template<class... Targets>
inline parameter
integers(const doc_string& label, Targets&&... tgts)
{
    return parameter{match::integers{}}
        .label(label)
        .target(std::forward<Targets>(tgts)...)
        .required(true).blocking(true).repeatable(true);
}

/** @brief limits number of matches: integers(3, "label", ...) = exactly 3 */
template<class Int, class Arg, class... Args, class = typename std::enable_if<
    std::is_integral<Int>::value &&
    !std::is_arithmetic<typename std::decay<Arg>::type>::value>::type>
inline parameter
integers(Int count, Arg&& arg, Args&&... args)
{
    return detail::with_count(detail::repeat_range{int(count)},
        integers(std::forward<Arg>(arg), std::forward<Args>(args)...));
}

/** @brief limits number of matches: integers({2,5}, "label", ...) = 2 to 5 */
template<std::size_t n, class... Args>
inline parameter
integers(const int (&range)[n], Args&&... args)
{
    return detail::with_count(detail::repeat_range{range},
        integers(std::forward<Args>(args)...));
}



/*************************************************************************//**
 *
 * @brief makes optional, blocking value parameter;
 *        matches any string that represents an integer
 *
 *****************************************************************************/
template<class... Targets>
inline parameter
opt_integer(const doc_string& label, Targets&&... tgts)
{
    return parameter{match::integers{}}
        .label(label)
        .target(std::forward<Targets>(tgts)...)
        .required(false).blocking(true).repeatable(false);
}

/** @brief {2,5} must not be mistaken for a label; use 'opt_integers' instead */
template<std::size_t n, class... Args>
parameter opt_integer(const int (&range)[n], Args&&... args) = delete;



/*************************************************************************//**
 *
 * @brief makes optional, blocking, repeatable value parameter;
 *        matches any string that represents an integer
 *
 *****************************************************************************/
template<class... Targets>
inline parameter
opt_integers(const doc_string& label, Targets&&... tgts)
{
    return parameter{match::integers{}}
        .label(label)
        .target(std::forward<Targets>(tgts)...)
        .required(false).blocking(true).repeatable(true);
}

/** @brief limits number of matches: opt_integers(3, "label", ...) = none or exactly 3 */
template<class Int, class Arg, class... Args, class = typename std::enable_if<
    std::is_integral<Int>::value &&
    !std::is_arithmetic<typename std::decay<Arg>::type>::value>::type>
inline parameter
opt_integers(Int count, Arg&& arg, Args&&... args)
{
    return detail::with_count(detail::repeat_range{int(count)},
        opt_integers(std::forward<Arg>(arg), std::forward<Args>(args)...));
}

/** @brief limits number of matches: opt_integers({2,5}, "label", ...) = none or 2 to 5 */
template<std::size_t n, class... Args>
inline parameter
opt_integers(const int (&range)[n], Args&&... args)
{
    return detail::with_count(detail::repeat_range{range},
        opt_integers(std::forward<Args>(args)...));
}



/*************************************************************************//**
 *
 * @brief makes catch-all value parameter
 *
 *****************************************************************************/
template<class... Targets>
inline parameter
any_other(Targets&&... tgts)
{
    return parameter{match::any}
        .target(std::forward<Targets>(tgts)...)
        .required(false).blocking(false).repeatable(true);
}



/*************************************************************************//**
 *
 * @brief makes catch-all value parameter with custom filter
 *
 *****************************************************************************/
template<class Filter, class... Targets, class = typename std::enable_if<
    traits::is_callable<Filter,bool(const char*)>::value ||
    traits::is_callable<Filter,subrange(const char*)>::value>::type>
inline parameter
any(Filter&& filter, Targets&&... tgts)
{
    return parameter{std::forward<Filter>(filter)}
        .target(std::forward<Targets>(tgts)...)
        .required(false).blocking(false).repeatable(true);
}




/*************************************************************************//**
 *
 * @brief group of parameters and/or other groups;
 *        can be configured to act as a group of alternatives (exclusive match)
 *
 *****************************************************************************/
class group :
    public detail::token<group>
{
    //---------------------------------------------------------------
    /**
        * @brief tagged union type that either stores a parameter or a group
        *        and provides a common interface to them
        *        could be replaced by std::variant in the future
        *
        *        Note to future self: do NOT try again to do this with
        *        dynamic polymorphism; there are a couple of
        *        nasty problems associated with it and the implementation
        *        becomes bloated and needlessly complicated.
        */
    template<class Param, class Group>
    struct child_t {
        enum class type : char {param, group};
    public:

        explicit
        child_t(const Param&  v)          : m_{v},            type_{type::param} {}
        child_t(      Param&& v) noexcept : m_{std::move(v)}, type_{type::param} {}

        explicit
        child_t(const Group&  g)          : m_{g},            type_{type::group} {}
        child_t(      Group&& g) noexcept : m_{std::move(g)}, type_{type::group} {}

        child_t(const child_t& src): type_{src.type_} {
            switch(type_) {
                default:
                case type::param: new(&m_)data{src.m_.param}; break;
                case type::group: new(&m_)data{src.m_.group}; break;
            }
        }

        child_t(child_t&& src) noexcept : type_{src.type_} {
            switch(type_) {
                default:
                case type::param: new(&m_)data{std::move(src.m_.param)}; break;
                case type::group: new(&m_)data{std::move(src.m_.group)}; break;
            }
        }

        child_t& operator = (const child_t& src) {
            //'src' might be '*this' or a descendant of '*this'
            return *this = child_t{src};
        }

        child_t& operator = (child_t&& other) noexcept {
            if(this == &other) return *this;
            child_t src{std::move(other)};
            destroy_content();
            type_ = src.type_;
            switch(type_) {
                default:
                case type::param: new(&m_)data{std::move(src.m_.param)}; break;
                case type::group: new(&m_)data{std::move(src.m_.group)}; break;
            }
            return *this;
        }

        ~child_t() {
            destroy_content();
        }

        const doc_string&
        doc() const noexcept {
            switch(type_) {
                default:
                case type::param: return m_.param.doc();
                case type::group: return m_.group.doc();
            }
        }

        bool blocking() const noexcept {
            switch(type_) {
                case type::param: return m_.param.blocking();
                case type::group: return m_.group.blocking();
                default: return false;
            }
        }
        bool repeatable() const noexcept {
            switch(type_) {
                case type::param: return m_.param.repeatable();
                case type::group: return m_.group.repeatable();
                default: return false;
            }
        }
        bool required() const noexcept {
            switch(type_) {
                case type::param: return m_.param.required();
                case type::group:
                    if(m_.group.empty()) return false;
                    return m_.group.exclusive() ? m_.group.all_required()
                                                : m_.group.any_required();
                default: return false;
            }
        }
        bool exclusive() const noexcept {
            switch(type_) {
                case type::group: return m_.group.exclusive();
                case type::param:
                default: return false;
            }
        }
        std::size_t param_count() const noexcept {
            switch(type_) {
                case type::group: return m_.group.param_count();
                case type::param:
                default: return std::size_t(1);
            }
        }
        std::size_t depth() const noexcept {
            switch(type_) {
                case type::group: return m_.group.depth();
                case type::param:
                default: return std::size_t(0);
            }
        }

        void execute_actions(const arg_string& arg) const {
            switch(type_) {
                default:
                case type::group: return;
                case type::param: m_.param.execute_actions(arg); break;
            }

        }

        void notify_repeated(arg_index idx) const {
            switch(type_) {
                default:
                case type::group: return;
                case type::param: m_.param.notify_repeated(idx); break;
            }
        }
        void notify_missing(arg_index idx) const {
            switch(type_) {
                default:
                case type::group: return;
                case type::param: m_.param.notify_missing(idx); break;
            }
        }
        void notify_blocked(arg_index idx) const {
            switch(type_) {
                default:
                case type::group: return;
                case type::param: m_.param.notify_blocked(idx); break;
            }
        }
        void notify_conflict(arg_index idx) const {
            switch(type_) {
                default:
                case type::group: return;
                case type::param: m_.param.notify_conflict(idx); break;
            }
        }

        bool is_param() const noexcept { return type_ == type::param; }
        bool is_group() const noexcept { return type_ == type::group; }

        Param& as_param() noexcept { return m_.param; }
        Group& as_group() noexcept { return m_.group; }

        const Param& as_param() const noexcept { return m_.param; }
        const Group& as_group() const noexcept { return m_.group; }

    private:
        void destroy_content() {
            switch(type_) {
                default:
                case type::param: m_.param.~Param(); break;
                case type::group: m_.group.~Group(); break;
            }
        }

        union data {
            data() {}

            data(const Param&  v)          : param{v} {}
            data(      Param&& v) noexcept : param{std::move(v)} {}

            data(const Group&  g)          : group{g} {}
            data(      Group&& g) noexcept : group{std::move(g)} {}
            ~data() {}

            Param param;
            Group group;
        };

        data m_;
        type type_;
    };


public:
    //---------------------------------------------------------------
    using child      = child_t<parameter,group>;
    using value_type = child;

private:
    using children_store = std::vector<child>;

public:
    using const_iterator = children_store::const_iterator;
    using iterator       = children_store::iterator;
    using size_type      = children_store::size_type;


    //---------------------------------------------------------------
    /**
     * @brief recursively iterates over all nodes
     */
    class depth_first_traverser
    {
    public:
        //-----------------------------------------------------
        struct context {
            context() = default;
            context(const group& p):
                parent{&p}, cur{p.begin()}, end{p.end()}
            {}
            const group* parent = nullptr;
            const_iterator cur;
            const_iterator end;
        };
        using context_list = std::vector<context>;

        //-----------------------------------------------------
        class memento {
            friend class depth_first_traverser;
            int level_;
            context context_;
        public:
            int level() const noexcept { return level_; }
            const child* param() const noexcept { return &(*context_.cur); }
        };

        depth_first_traverser() = default;

        explicit
        depth_first_traverser(const group& cur): stack_{} {
            if(!cur.empty()) stack_.emplace_back(cur);
        }

        explicit operator bool() const noexcept {
            return !stack_.empty();
        }

        int level() const noexcept {
            return int(stack_.size());
        }

        bool is_first_in_parent() const noexcept {
            if(stack_.empty()) return false;
            return (stack_.back().cur == stack_.back().parent->begin());
        }

        bool is_last_in_parent() const noexcept {
            if(stack_.empty()) return false;
            return (stack_.back().cur+1 == stack_.back().end);
        }

        bool is_last_in_path() const noexcept {
            if(stack_.empty()) return false;
            for(const auto& t : stack_) {
                if(t.cur+1 != t.end) return false;
            }
            const auto& top = stack_.back();
            //if we have to descend into group on next ++ => not last in path
            if(top.cur->is_group() && !top.cur->as_group().empty()) return false;
            return true;
        }

        /** @brief inside a group of alternatives >= minlevel */
        bool is_alternative(int minlevel = 0) const noexcept {
            if(stack_.empty()) return false;
            if(minlevel > 0) minlevel -= 1;
            if(minlevel >= int(stack_.size())) return false;
            return std::any_of(stack_.begin() + minlevel, stack_.end(),
                [](const context& c) { return c.parent->exclusive(); });
        }

        /** @brief repeatable or inside a repeatable group >= minlevel */
        bool is_repeatable(int minlevel = 0) const noexcept {
            if(stack_.empty()) return false;
            if(stack_.back().cur->repeatable()) return true;
            if(minlevel > 0) minlevel -= 1;
            if(minlevel >= int(stack_.size())) return false;
            return std::any_of(stack_.begin() + minlevel, stack_.end(),
                [](const context& c) { return c.parent->repeatable(); });
        }

        /** @brief inside a particular group */
        bool is_inside(const group* g) const noexcept {
            if(!g) return false;
            return std::any_of(stack_.begin(), stack_.end(),
                [g](const context& c) { return c.parent == g; });
        }

        /** @brief inside group with joinable flags */
        bool joinable() const noexcept {
            if(stack_.empty()) return false;
            return std::any_of(stack_.begin(), stack_.end(),
                [](const context& c) { return c.parent->joinable(); });
        }

        const context_list&
        stack() const {
            return stack_;
        }

        /** @brief innermost repeat group */
        const group*
        innermost_repeat_group() const noexcept {
            auto i = std::find_if(stack_.rbegin(), stack_.rend(),
                [](const context& c) { return c.parent->repeatable(); });
            return i != stack_.rend() ? i->parent : nullptr;
        }

        /** @brief innermost exclusive (alternatives) group */
        const group*
        innermost_exclusive_group() const noexcept {
            auto i = std::find_if(stack_.rbegin(), stack_.rend(),
                [](const context& c) { return c.parent->exclusive(); });
            return i != stack_.rend() ? i->parent : nullptr;
        }

        /** @brief innermost blocking group */
        const group*
        innermost_blocking_group() const noexcept {
            auto i = std::find_if(stack_.rbegin(), stack_.rend(),
                [](const context& c) { return c.parent->blocking(); });
            return i != stack_.rend() ? i->parent : nullptr;
        }

        /** @brief returns the outermost group that will be left on next ++*/
        const group*
        outermost_blocking_group_fully_explored() const noexcept {
            if(stack_.empty()) return nullptr;

            const group* g = nullptr;
            for(auto i = stack_.rbegin(); i != stack_.rend(); ++i) {
                if(i->cur+1 == i->end) {
                    if(i->parent->blocking()) g = i->parent;
                } else {
                    return g;
                }
            }
            return g;
        }

        /** @brief outermost join group */
        const group*
        outermost_join_group() const noexcept {
            auto i = std::find_if(stack_.begin(), stack_.end(),
                [](const context& c) { return c.parent->joinable(); });
            return i != stack_.end() ? i->parent : nullptr;
        }

        const group* root() const noexcept {
            return stack_.empty() ? nullptr : stack_.front().parent;
        }

        /** @brief common flag prefix of all flags in current group */
        arg_string common_flag_prefix() const noexcept {
            if(stack_.empty()) return "";
            auto g = outermost_join_group();
            return g ? g->common_flag_prefix() : arg_string("");
        }

        const child&
        operator * () const noexcept {
            return *stack_.back().cur;
        }

        const child*
        operator -> () const noexcept {
            return &(*stack_.back().cur);
        }

        const group&
        parent() const noexcept {
            return *(stack_.back().parent);
        }


        /** @brief go to next element of depth first search */
        depth_first_traverser&
        operator ++ () {
            if(stack_.empty()) return *this;
            //at group -> descend into group
            if(stack_.back().cur->is_group() &&
               !stack_.back().cur->as_group().empty())
            {
                stack_.emplace_back(stack_.back().cur->as_group());
            }
            else {
                next_sibling();
            }
            return *this;
        }

        /** @brief go to next sibling of current */
        depth_first_traverser&
        next_sibling() {
            if(stack_.empty()) return *this;
            ++stack_.back().cur;
            //at the end of current group?
            while(stack_.back().cur == stack_.back().end) {
                //go to parent
                stack_.pop_back();
                if(stack_.empty()) return *this;
                //go to next sibling in parent
                ++stack_.back().cur;
            }
            return *this;
        }

        /** @brief go to next position after siblings of current */
        depth_first_traverser&
        next_after_siblings() {
            if(stack_.empty()) return *this;
            stack_.back().cur = stack_.back().end-1;
            next_sibling();
            return *this;
        }

        /**
         * @brief
         */
        depth_first_traverser&
        back_to_ancestor(const group* g) {
            if(!g) return *this;
            while(!stack_.empty()) {
                const auto& top = stack_.back().cur;
                if(top->is_group() && &(top->as_group()) == g) return *this;
                stack_.pop_back();
            }
            return *this;
        }

        /** @brief don't visit next siblings, go back to parent on next ++
         *         note: renders siblings unreachable for *this
         **/
        depth_first_traverser&
        skip_siblings() {
            if(stack_.empty()) return *this;
            //future increments won't visit subsequent siblings:
            stack_.back().end = stack_.back().cur+1;
            return *this;
        }

        /** @brief skips all other alternatives in surrounding exclusive groups
         *         on next ++
         *         note: renders alternatives unreachable for *this
        */
        depth_first_traverser&
        skip_alternatives() {
            if(stack_.empty()) return *this;

            //exclude all other alternatives in surrounding groups
            //by making their current position the last one
            for(auto& c : stack_) {
                if(c.parent && c.parent->exclusive() && c.cur < c.end)
                    c.end = c.cur+1;
            }

            return *this;
        }

        void invalidate() {
            stack_.clear();
        }

        inline friend bool operator == (const depth_first_traverser& a,
                                        const depth_first_traverser& b)
        {
            if(a.stack_.empty() || b.stack_.empty()) return false;

            //parents not the same -> different position
            if(a.stack_.back().parent != b.stack_.back().parent) return false;

            bool aEnd = a.stack_.back().cur == a.stack_.back().end;
            bool bEnd = b.stack_.back().cur == b.stack_.back().end;
            //either both at the end of the same parent => same position
            if(aEnd && bEnd) return true;
            //or only one at the end => not at the same position
            if(aEnd || bEnd) return false;
            return std::addressof(*a.stack_.back().cur) ==
                   std::addressof(*b.stack_.back().cur);
        }
        inline friend bool operator != (const depth_first_traverser& a,
                                        const depth_first_traverser& b)
        {
            return !(a == b);
        }

        memento
        undo_point() const {
            memento m;
            m.level_ = int(stack_.size());
            if(!stack_.empty()) m.context_ = stack_.back();
            return m;
        }

        void undo(const memento& m) {
            if(m.level_ < 1) return;
            if(m.level_ <= int(stack_.size())) {
                stack_.erase(stack_.begin() + m.level_, stack_.end());
                stack_.back() = m.context_;
            }
            else if(stack_.empty() && m.level_ == 1) {
                stack_.push_back(m.context_);
            }
        }

    private:
        context_list stack_;
    };


    //---------------------------------------------------------------
    group() = default;

    template<class Param, class... Params>
    explicit
    group(doc_string docstr, Param param, Params... params):
        children_{}, exclusive_{false}, joinable_{false}, scoped_{true}
    {
        doc(std::move(docstr));
        push_back(std::move(param), std::move(params)...);
    }

    template<class... Params>
    explicit
    group(parameter param, Params... params):
        children_{}, exclusive_{false}, joinable_{false}, scoped_{true}
    {
        push_back(std::move(param), std::move(params)...);
    }

    template<class P2, class... Ps>
    explicit
    group(group p1, P2 p2, Ps... ps):
        children_{}, exclusive_{false}, joinable_{false}, scoped_{true}
    {
        push_back(std::move(p1), std::move(p2), std::move(ps)...);
    }


    //-----------------------------------------------------
    group(const group&) = default;
    group(group&&) = default;


    //---------------------------------------------------------------
    group& operator = (const group&) = default;
    group& operator = (group&&) = default;


    //---------------------------------------------------------------
    /** @brief determines if a command line argument can be matched by a
     *         combination of (partial) matches through any number of children
     */
    group& joinable(bool yes) {
        joinable_ = yes;
        return *this;
    }

    /** @brief returns if a command line argument can be matched by a
     *         combination of (partial) matches through any number of children
     */
    bool joinable() const noexcept {
        return joinable_;
    }


    //---------------------------------------------------------------
    /** @brief turns explicit scoping on or off
     *         operators , & | and other combinating functions will
     *         not merge groups that are marked as scoped
     */
    group& scoped(bool yes) {
        scoped_ = yes;
        return *this;
    }

    /** @brief returns true if operators , & | and other combinating functions
     *         will merge groups and false otherwise
     */
    bool scoped() const noexcept
    {
        return scoped_;
    }


    //---------------------------------------------------------------
    /** @brief determines if children are mutually exclusive alternatives */
    group& exclusive(bool yes) {
        exclusive_ = yes;
        return *this;
    }
    /** @brief returns if children are mutually exclusive alternatives */
    bool exclusive() const noexcept {
        return exclusive_;
    }


    //---------------------------------------------------------------
    /** @brief returns true, if any child is required to match */
    bool any_required() const
    {
        return std::any_of(children_.begin(), children_.end(),
            [](const child& n){ return n.required(); });
    }
    /** @brief returns true, if all children are required to match */
    bool all_required() const
    {
        return std::all_of(children_.begin(), children_.end(),
            [](const child& n){ return n.required(); });
    }


    //---------------------------------------------------------------
    /** @brief returns true if any child is optional (=non-required) */
    bool any_optional() const {
        return !all_required();
    }
    /** @brief returns true if all children are optional (=non-required) */
    bool all_optional() const {
        return !any_required();
    }


    //---------------------------------------------------------------
    /** @brief returns if the entire group is blocking / positional */
    bool blocking() const noexcept {
        return token<group>::blocking() || (exclusive() && all_blocking());
    }
    //-----------------------------------------------------
    /** @brief determines if the entire group is blocking / positional */
    group& blocking(bool yes) {
        return token<group>::blocking(yes);
    }

    //---------------------------------------------------------------
    /** @brief returns true if any child is blocking */
    bool any_blocking() const
    {
        return std::any_of(children_.begin(), children_.end(),
            [](const child& n){ return n.blocking(); });
    }
    //---------------------------------------------------------------
    /** @brief returns true if all children is blocking */
    bool all_blocking() const
    {
        return std::all_of(children_.begin(), children_.end(),
            [](const child& n){ return n.blocking(); });
    }


    //---------------------------------------------------------------
    /** @brief returns if any child is a value parameter (recursive) */
    bool any_flagless() const
    {
        return std::any_of(children_.begin(), children_.end(),
            [](const child& p){
                return p.is_param() && p.as_param().flags().empty();
            });
    }
    /** @brief returns if all children are value parameters (recursive) */
    bool all_flagless() const
    {
        return std::all_of(children_.begin(), children_.end(),
            [](const child& p){
                return p.is_param() && p.as_param().flags().empty();
            });
    }


    //---------------------------------------------------------------
    /** @brief adds child parameter at the end */
    group&
    push_back(const parameter& v) {
        children_.emplace_back(v);
        return *this;
    }
    //-----------------------------------------------------
    /** @brief adds child parameter at the end */
    group&
    push_back(parameter&& v) {
        children_.emplace_back(std::move(v));
        return *this;
    }
    //-----------------------------------------------------
    /** @brief adds child group at the end */
    group&
    push_back(const group& g) {
        children_.emplace_back(g);
        return *this;
    }
    //-----------------------------------------------------
    /** @brief adds child group at the end */
    group&
    push_back(group&& g) {
        children_.emplace_back(std::move(g));
        return *this;
    }


    //-----------------------------------------------------
    /** @brief adds children (groups and/or parameters) */
    template<class Param1, class Param2, class... Params>
    group&
    push_back(Param1&& param1, Param2&& param2, Params&&... params)
    {
        children_.reserve(children_.size() + 2 + sizeof...(params));
        push_back(std::forward<Param1>(param1));
        push_back(std::forward<Param2>(param2), std::forward<Params>(params)...);
        return *this;
    }


    //---------------------------------------------------------------
    /** @brief adds child parameter at the beginning */
    group&
    push_front(const parameter& v) {
        children_.emplace(children_.begin(), v);
        return *this;
    }
    //-----------------------------------------------------
    /** @brief adds child parameter at the beginning */
    group&
    push_front(parameter&& v) {
        children_.emplace(children_.begin(), std::move(v));
        return *this;
    }
    //-----------------------------------------------------
    /** @brief adds child group at the beginning */
    group&
    push_front(const group& g) {
        children_.emplace(children_.begin(), g);
        return *this;
    }
    //-----------------------------------------------------
    /** @brief adds child group at the beginning */
    group&
    push_front(group&& g) {
        children_.emplace(children_.begin(), std::move(g));
        return *this;
    }


    //---------------------------------------------------------------
    /** @brief adds all children of other group at the end */
    group&
    merge(group&& g)
    {
        children_.insert(children_.end(),
                      std::make_move_iterator(g.begin()),
                      std::make_move_iterator(g.end()));
        return *this;
    }
    //-----------------------------------------------------
    /** @brief adds all children of several other groups at the end */
    template<class... Groups>
    group&
    merge(group&& g1, group&& g2, Groups&&... gs)
    {
        merge(std::move(g1));
        merge(std::move(g2), std::forward<Groups>(gs)...);
        return *this;
    }


    //---------------------------------------------------------------
    /** @brief indexed, nutable access to child */
    child& operator [] (size_type index) noexcept {
        return children_[index];
    }
    /** @brief indexed, non-nutable access to child */
    const child& operator [] (size_type index) const noexcept {
        return children_[index];
    }

    //---------------------------------------------------------------
    /** @brief mutable access to first child */
          child& front()       noexcept { return children_.front(); }
    /** @brief non-mutable access to first child */
    const child& front() const noexcept { return children_.front(); }
    //-----------------------------------------------------
    /** @brief mutable access to last child */
          child& back()       noexcept { return children_.back(); }
    /** @brief non-mutable access to last child */
    const child& back() const noexcept { return children_.back(); }


    //---------------------------------------------------------------
    /** @brief returns true, if group has no children, false otherwise */
    bool empty() const noexcept     { return children_.empty(); }

    /** @brief returns number of children */
    size_type size() const noexcept { return children_.size(); }

    /** @brief returns number of nested levels; 1 for a flat group */
    size_type depth() const {
        size_type n = 0;
        for(const auto& c : children_) {
            auto l = 1 + c.depth();
            if(l > n) n = l;
        }
        return n;
    }


    //---------------------------------------------------------------
    /** @brief returns mutating iterator to position of first element */
          iterator  begin()       noexcept { return children_.begin(); }
    /** @brief returns non-mutating iterator to position of first element */
    const_iterator  begin() const noexcept { return children_.begin(); }
    /** @brief returns non-mutating iterator to position of first element */
    const_iterator cbegin() const noexcept { return children_.begin(); }

    /** @brief returns mutating iterator to position one past the last element */
          iterator  end()         noexcept { return children_.end(); }
    /** @brief returns non-mutating iterator to position one past the last element */
    const_iterator  end()   const noexcept { return children_.end(); }
    /** @brief returns non-mutating iterator to position one past the last element */
    const_iterator cend()   const noexcept { return children_.end(); }


    //---------------------------------------------------------------
    /** @brief returns augmented iterator for depth first searches
     *  @details traverser knows end of iteration and can skip over children
     */
    depth_first_traverser
    begin_dfs() const noexcept {
        return depth_first_traverser{*this};
    }


    //---------------------------------------------------------------
    /** @brief returns recursive parameter count */
    size_type param_count() const {
        size_type c = 0;
        for(const auto& n : children_) {
            c += n.param_count();
        }
        return c;
    }


    //---------------------------------------------------------------
    /** @brief returns range of all flags (recursive) */
    arg_list all_flags() const
    {
        std::vector<arg_string> all;
        gather_flags(children_, all);
        return all;
    }

    /** @brief returns true, if no flag occurs as true
     *         prefix of any other flag (identical flags will be ignored) */
    bool flags_are_prefix_free() const
    {
        //(flag, true if case-insensitive)
        std::vector<std::pair<arg_string,bool>> fs;
        gather_flags_with_case(children_, fs);

        for(auto i = fs.begin(), e = fs.end(); i != e; ++i) {
            for(auto j = i+1; j != e; ++j) {
                const bool nocase = i->second || j->second;
                const auto a = nocase ? str::ascii_lower(i->first) : i->first;
                const auto b = nocase ? str::ascii_lower(j->first) : j->first;
                if(!a.empty() && !b.empty() && a != b &&
                   (str::has_prefix(a,b) || str::has_prefix(b,a))) return false;
            }
        }

        return true;
    }


    //---------------------------------------------------------------
    /** @brief returns longest common prefix of all flags */
    arg_string common_flag_prefix() const
    {
        arg_list prefixes;
        gather_prefixes(children_, prefixes);
        return str::longest_common_prefix(prefixes);
    }


private:
    //---------------------------------------------------------------
    static void
    gather_flags(const children_store& nodes, arg_list& all)
    {
        for(const auto& p : nodes) {
            if(p.is_group()) {
                gather_flags(p.as_group().children_, all);
            }
            else {
                const auto& pf = p.as_param().flags();
                using std::begin;
                using std::end;
                if(!pf.empty()) all.insert(end(all), begin(pf), end(pf));
            }
        }
    }
    //---------------------------------------------------------------
    static void
    gather_flags_with_case(const children_store& nodes,
                           std::vector<std::pair<arg_string,bool>>& all)
    {
        for(const auto& p : nodes) {
            if(p.is_group()) {
                gather_flags_with_case(p.as_group().children_, all);
            }
            else {
                for(const auto& f : p.as_param().flags()) {
                    all.emplace_back(f, p.as_param().nocase());
                }
            }
        }
    }
    //---------------------------------------------------------------
    static void
    gather_prefixes(const children_store& nodes, arg_list& all)
    {
        for(const auto& p : nodes) {
            if(p.is_group()) {
                gather_prefixes(p.as_group().children_, all);
            }
            else if(!p.as_param().flags().empty()) {
                auto pfx = str::longest_common_prefix(p.as_param().flags());
                if(!pfx.empty()) all.push_back(std::move(pfx));
            }
        }
    }

    //---------------------------------------------------------------
    children_store children_;
    bool exclusive_ = false;
    bool joinable_ = false;
    bool scoped_ = false;
};



/*************************************************************************//**
 *
 * @brief group or parameter
 *
 *****************************************************************************/
using pattern = group::child;



/*************************************************************************//**
 *
 * @brief helpers (NOT FOR DIRECT USE IN CLIENT CODE!)
 *        no interface guarantees; might be changed or removed in the future
 *
 *****************************************************************************/
namespace detail {

/** @brief returns true, if only flags can match first */
inline bool
starts_with_flag(const pattern& p)
{
    if(p.is_param()) return !p.as_param().flags().empty();
    const auto& g = p.as_group();
    if(g.empty()) return false;
    if(g.exclusive() || !g.front().blocking()) {
        return std::all_of(g.begin(), g.end(), starts_with_flag);
    }
    return starts_with_flag(g.front());
}

inline bool is_option_led(const group&);

/** @brief returns true, if nothing has to match */
inline bool
is_optional(const pattern& p)
{
    if(p.is_param()) return !p.as_param().required();
    const auto& g = p.as_group();
    if(g.empty() || is_option_led(g)) return true;
    return g.exclusive() ? std::any_of(g.begin(), g.end(), is_optional)
                         : std::all_of(g.begin(), g.end(), is_optional);
}

/** @brief returns true, if group is a sequence that starts with an
 *         optional flag, e.g. [-n <times>];
 *         all other members are only reachable after that flag */
inline bool
is_option_led(const group& g)
{
    return g.size() > 1 && !g.exclusive() && g.front().blocking() &&
           is_optional(g.front()) && starts_with_flag(g.front());
}

} // namespace detail



/*************************************************************************//**
 *
 * @brief apply an action to all parameters in a group
 *
 *****************************************************************************/
template<class Action>
void for_all_params(group& g, Action&& action)
{
    for(auto& p : g) {
        if(p.is_group()) {
            for_all_params(p.as_group(), action);
        }
        else {
            action(p.as_param());
        }
    }
}

template<class Action>
void for_all_params(const group& g, Action&& action)
{
    for(auto& p : g) {
        if(p.is_group()) {
            for_all_params(p.as_group(), action);
        }
        else {
            action(p.as_param());
        }
    }
}



/*************************************************************************//**
 *
 * @brief makes a group of parameters and/or groups
 *
 *****************************************************************************/
//members like push_back or scoped return a reference to the group itself
//=> 'move' avoids copying the entire group in each operator call
inline group
operator , (parameter a, parameter b)
{
    return std::move(group{std::move(a), std::move(b)}.scoped(false));
}

//---------------------------------------------------------
inline group
operator , (parameter a, group b)
{
    return std::move(!b.scoped() && !b.blocking() && !b.exclusive() && !b.repeatable()
        && !b.joinable() && (b.doc().empty() || b.doc() == a.doc())
       ? b.push_front(std::move(a))
       : group{std::move(a), std::move(b)}.scoped(false));
}

//---------------------------------------------------------
inline group
operator , (group a, parameter b)
{
    return std::move(!a.scoped() && !a.blocking() && !a.exclusive() && !a.repeatable()
        && !a.joinable() && (a.doc().empty() || a.doc() == b.doc())
       ? a.push_back(std::move(b))
       : group{std::move(a), std::move(b)}.scoped(false));
}

//---------------------------------------------------------
inline group
operator , (group a, group b)
{
    return std::move(!a.scoped() && !a.blocking() && !a.exclusive() && !a.repeatable()
        && !a.joinable() && (a.doc().empty() || a.doc() == b.doc())
       ? a.push_back(std::move(b))
       : group{std::move(a), std::move(b)}.scoped(false));
}



/*************************************************************************//**
 *
 * @brief makes a group of alternative parameters or groups
 *
 *****************************************************************************/
template<class Param, class... Params>
inline group
one_of(Param param, Params... params)
{
    return std::move(group{std::move(param), std::move(params)...}.exclusive(true));
}


/*************************************************************************//**
 *
 * @brief makes a group of alternative parameters or groups
 *
 *****************************************************************************/
inline group
operator | (parameter a, parameter b)
{
    return std::move(group{std::move(a), std::move(b)}.scoped(false).exclusive(true));
}

//-------------------------------------------------------------------
inline group
operator | (parameter a, group b)
{
    return std::move(!b.scoped() && b.exclusive() && !b.repeatable() && !b.joinable()
        && a.blocking() == b.blocking()
        && (b.doc().empty() || b.doc() == a.doc())
        ? b.push_front(std::move(a))
        : group{std::move(a), std::move(b)}.scoped(false).exclusive(true));
}

//-------------------------------------------------------------------
inline group
operator | (group a, parameter b)
{
    return std::move(!a.scoped() && a.exclusive() && !a.repeatable() && !a.joinable()
        && a.blocking() == b.blocking()
        && (a.doc().empty() || a.doc() == b.doc())
        ? a.push_back(std::move(b))
        : group{std::move(a), std::move(b)}.scoped(false).exclusive(true));
}

inline group
operator | (group a, group b)
{
    return std::move(!a.scoped() && a.exclusive() && !a.repeatable() && !a.joinable()
        && a.blocking() == b.blocking()
        && (a.doc().empty() || a.doc() == b.doc())
        ? a.push_back(std::move(b))
        : group{std::move(a), std::move(b)}.scoped(false).exclusive(true));
}



/*************************************************************************//**
 *
 * @brief helpers (NOT FOR DIRECT USE IN CLIENT CODE!)
 *        no interface guarantees; might be changed or removed in the future
 *
 *****************************************************************************/
namespace detail {

inline void set_blocking(bool) {}

template<class P, class... Ps>
void set_blocking(bool yes, P& p, Ps&... ps) {
    p.blocking(yes);
    set_blocking(yes, ps...);
}

} // namespace detail


/*************************************************************************//**
 *
 * @brief makes a parameter/group sequence by making all input objects blocking
 *
 *****************************************************************************/
template<class Param, class... Params>
inline group
in_sequence(Param param, Params... params)
{
    detail::set_blocking(true, param, params...);
    return std::move(group{std::move(param), std::move(params)...}.scoped(true));
}


/*************************************************************************//**
 *
 * @brief makes a parameter/group sequence by making all input objects blocking
 *
 *****************************************************************************/
inline group
operator & (parameter a, parameter b)
{
    a.blocking(true);
    b.blocking(true);
    return std::move(group{std::move(a), std::move(b)}.scoped(true));
}

//---------------------------------------------------------
inline group
operator & (parameter a, group b)
{
    a.blocking(true);
    b.blocking(true);
    return std::move(group{std::move(a), std::move(b)}.scoped(true));
}

//---------------------------------------------------------
inline group
operator & (group a, parameter b)
{
    b.blocking(true);
    if(a.all_blocking() && !a.exclusive() && !a.repeatable() && !a.joinable()
        && (a.doc().empty() || a.doc() == b.doc()))
    {
        return std::move(a.push_back(std::move(b)));
    }
    else {
        a.blocking(true);
        return std::move(group{std::move(a), std::move(b)}.scoped(true));
    }
}

inline group
operator & (group a, group b)
{
    b.blocking(true);
    if(a.all_blocking() && !a.exclusive() && !a.repeatable()
        && !a.joinable() && (a.doc().empty() || a.doc() == b.doc()))
    {
        return std::move(a.push_back(std::move(b)));
    }
    else {
        a.blocking(true);
        return std::move(group{std::move(a), std::move(b)}.scoped(true));
    }
}



/*************************************************************************//**
 *
 * @brief makes a group of parameters and/or groups
 *        where all single char flag params ("-a", "b", ...) are joinable
 *
 *****************************************************************************/
inline group
joinable(group g) {
    return std::move(g.joinable(true));
}

//-------------------------------------------------------------------
template<class... Params>
inline group
joinable(parameter param, Params... params)
{
    return std::move(group{std::move(param), std::move(params)...}.joinable(true));
}

template<class P2, class... Ps>
inline group
joinable(group p1, P2 p2, Ps... ps)
{
    return std::move(group{std::move(p1), std::move(p2), std::move(ps)...}.joinable(true));
}

template<class Param, class... Params>
inline group
joinable(doc_string docstr, Param param, Params... params)
{
    return std::move(group{std::move(param), std::move(params)...}
                .joinable(true).doc(std::move(docstr)));
}



/*************************************************************************//**
 *
 * @brief makes a repeatable copy of a parameter
 *
 *****************************************************************************/
inline parameter
repeatable(parameter p) {
    return std::move(p.repeatable(true));
}

/*************************************************************************//**
 *
 * @brief makes a repeatable copy of a group
 *
 *****************************************************************************/
inline group
repeatable(group g) {
    return std::move(g.repeatable(true));
}



/*************************************************************************//**
 *
 * @brief makes a group of parameters and/or groups
 *        that is repeatable as a whole
 *        Note that a repeatable group consisting entirely of non-blocking
 *        children is equivalent to a non-repeatable group of
 *        repeatable children.
 *
 *****************************************************************************/
template<class P2, class... Ps>
inline group
repeatable(parameter p1, P2 p2, Ps... ps)
{
    return std::move(group{std::move(p1), std::move(p2),
                 std::move(ps)...}.repeatable(true));
}

template<class P2, class... Ps>
inline group
repeatable(group p1, P2 p2, Ps... ps)
{
    return std::move(group{std::move(p1), std::move(p2),
                 std::move(ps)...}.repeatable(true));
}



/*************************************************************************//**
 *
 * @brief makes a parameter greedy (match with top priority)
 *
 *****************************************************************************/
inline parameter
greedy(parameter p) {
    return std::move(p.greedy(true));
}

inline parameter
operator ! (parameter p) {
    return greedy(std::move(p));
}



/*************************************************************************//**
 *
 * @brief recursively prepends a prefix to all flags
 *
 *****************************************************************************/
inline parameter&&
with_prefix(const arg_string& prefix, parameter&& p) {
    return std::move(with_prefix(prefix, p));
}


//-------------------------------------------------------------------
inline group&
with_prefix(const arg_string& prefix, group& g)
{
    for(auto& p : g) {
        if(p.is_group()) {
            with_prefix(prefix, p.as_group());
        } else {
            with_prefix(prefix, p.as_param());
        }
    }
    return g;
}


inline group&&
with_prefix(const arg_string& prefix, group&& params)
{
    return std::move(with_prefix(prefix, params));
}


template<class Param, class... Params>
inline group
with_prefix(arg_string prefix, Param&& param, Params&&... params)
{
    return with_prefix(prefix, group{std::forward<Param>(param),
                                     std::forward<Params>(params)...});
}



/*************************************************************************//**
 *
 * @brief recursively prepends a prefix to all flags
 *
 * @param shortpfx : used for single-letter flags
 * @param longpfx  : used for flags with length > 1
 *
 *****************************************************************************/
inline parameter&&
with_prefixes_short_long(const arg_string& shortpfx, const arg_string& longpfx,
                         parameter&& p)
{
    return std::move(with_prefixes_short_long(shortpfx, longpfx, p));
}


//-------------------------------------------------------------------
inline group&
with_prefixes_short_long(const arg_string& shortFlagPrefix,
                         const arg_string& longFlagPrefix,
                         group& g)
{
    for(auto& p : g) {
        if(p.is_group()) {
            with_prefixes_short_long(shortFlagPrefix, longFlagPrefix, p.as_group());
        } else {
            with_prefixes_short_long(shortFlagPrefix, longFlagPrefix, p.as_param());
        }
    }
    return g;
}


inline group&&
with_prefixes_short_long(const arg_string& shortFlagPrefix,
                         const arg_string& longFlagPrefix,
                         group&& params)
{
    return std::move(with_prefixes_short_long(shortFlagPrefix, longFlagPrefix,
                                              params));
}


template<class Param, class... Params>
inline group
with_prefixes_short_long(const arg_string& shortFlagPrefix,
                         const arg_string& longFlagPrefix,
                         Param&& param, Params&&... params)
{
    return with_prefixes_short_long(shortFlagPrefix, longFlagPrefix,
                                    group{std::forward<Param>(param),
                                          std::forward<Params>(params)...});
}



/*************************************************************************//**
 *
 * @brief recursively appends a suffix to all flags
 *
 *****************************************************************************/
inline parameter&&
with_suffix(const arg_string& suffix, parameter&& p) {
    return std::move(with_suffix(suffix, p));
}


//-------------------------------------------------------------------
inline group&
with_suffix(const arg_string& suffix, group& g)
{
    for(auto& p : g) {
        if(p.is_group()) {
            with_suffix(suffix, p.as_group());
        } else {
            with_suffix(suffix, p.as_param());
        }
    }
    return g;
}


inline group&&
with_suffix(const arg_string& suffix, group&& params)
{
    return std::move(with_suffix(suffix, params));
}


template<class Param, class... Params>
inline group
with_suffix(arg_string suffix, Param&& param, Params&&... params)
{
    return with_suffix(suffix, group{std::forward<Param>(param),
                                     std::forward<Params>(params)...});
}



/*************************************************************************//**
 *
 * @brief recursively appends a suffix to all flags
 *
 * @param shortsfx : used for single-letter flags
 * @param longsfx  : used for flags with length > 1
 *
 *****************************************************************************/
inline parameter&&
with_suffixes_short_long(const arg_string& shortsfx, const arg_string& longsfx,
                         parameter&& p)
{
    return std::move(with_suffixes_short_long(shortsfx, longsfx, p));
}


//-------------------------------------------------------------------
inline group&
with_suffixes_short_long(const arg_string& shortFlagSuffix,
                         const arg_string& longFlagSuffix,
                         group& g)
{
    for(auto& p : g) {
        if(p.is_group()) {
            with_suffixes_short_long(shortFlagSuffix, longFlagSuffix, p.as_group());
        } else {
            with_suffixes_short_long(shortFlagSuffix, longFlagSuffix, p.as_param());
        }
    }
    return g;
}


inline group&&
with_suffixes_short_long(const arg_string& shortFlagSuffix,
                         const arg_string& longFlagSuffix,
                         group&& params)
{
    return std::move(with_suffixes_short_long(shortFlagSuffix, longFlagSuffix,
                                              params));
}


template<class Param, class... Params>
inline group
with_suffixes_short_long(const arg_string& shortFlagSuffix,
                         const arg_string& longFlagSuffix,
                         Param&& param, Params&&... params)
{
    return with_suffixes_short_long(shortFlagSuffix, longFlagSuffix,
                                    group{std::forward<Param>(param),
                                          std::forward<Params>(params)...});
}








/*************************************************************************//**
 *
 * @brief parsing implementation details
 *
 *****************************************************************************/

namespace detail {


/*************************************************************************//**
 *
 * @brief flat, index-based view of a command line interface;
 *        all parameters and groups are nodes in depth-first order,
 *        node 0 is the outermost group
 *
 *****************************************************************************/
class cli_nodes
{
public:
    using index_t = int;

    struct node {
        const pattern*   ptr = nullptr;    //nullptr for outermost group
        const parameter* param = nullptr;  //nullptr for groups
        const group*     grp = nullptr;    //nullptr for parameters
        index_t parent = -1;
        index_t end = 0;                   //one past the last descendant
        int position = 0;                  //position within parent
        int depth = 0;
        std::vector<index_t> children;
        //positional = must be matched at its position within the parent group
        bool blocking = false;
        bool repeatable = false;
        //parameters: number of arguments that have to/can match
        int minRepeat = 1;
        int maxRepeat = 1;
        bool exclusive = false;
        bool inRepeatGroup = false;
        //at least one argument must match, even if nothing else in it matched
        bool needed = false;
        //sequence that starts with an optional flag, e.g. [-n <times>]
        //=> all other elements are only reachable after the flag matched
        bool optionLed = false;
        //sequence that consists only of positional elements
        bool strictSequence = false;
        //parameter that should only match if no other one does
        bool catchAll = false;
        //part of a joinable group
        bool joinable = false;
        //contains value parameters that can match if nothing else in
        //here has matched before
        bool offersValues = false;
        //position of the next sibling (or this node itself) that has to
        //match before anything behind it can match
        int nextBarrier = 0;
    };

    explicit
    cli_nodes(const group& root) {
        add(nullptr, nullptr, &root, -1, 0, false);
        index_flags();
    }

    const node& operator [] (index_t i) const { return nodes_[std::size_t(i)]; }

    index_t size() const noexcept { return index_t(nodes_.size()); }

    bool is_inside(index_t n, index_t ancestor) const {
        return n >= ancestor && n < (*this)[ancestor].end;
    }

    /** @brief depth of the innermost group that contains both nodes */
    int common_depth(index_t a, index_t b) const {
        if(a == b && a > 0) a = (*this)[a].parent;
        while(a != b) {
            if(a > b) a = (*this)[a].parent; else b = (*this)[b].parent;
        }
        return (*this)[a].depth;
    }

    /** @brief child of 'ancestor' that contains (or is) node 'n' */
    index_t child_towards(index_t ancestor, index_t n) const {
        while((*this)[n].parent != ancestor) n = (*this)[n].parent;
        return n;
    }

    /** @brief indices of all joinable groups */
    const std::vector<index_t>& joinable_groups() const noexcept {
        return joinableGroups_;
    }

    /** @brief indices of all parameters without flags */
    const std::vector<index_t>& values() const noexcept { return values_; }

    bool any_greedy() const noexcept { return anyGreedy_; }

    /** @brief true, if there are required positional parameters */
    bool any_barrier() const noexcept { return anyBarrier_; }

    /** @brief indices of all parameters with a flag that is a prefix of 'arg'
     *         in ascending order */
    std::vector<index_t> flags_matching(const arg_string& arg) const
    {
        std::vector<index_t> found;
        if(flags_.empty()) return found;

        auto hash = hash_seed();
        const auto n = (std::min)(arg.size(), longestFlag_);
        for(arg_string::size_type i = 0; i < n; ++i) {
            hash = extended_hash(hash, arg[i]);
            for(int f = buckets_[bucket(hash)]; f >= 0;
                f = flags_[std::size_t(f)].next)
            {
                const auto& flag = flags_[std::size_t(f)];
                if(flag.hash == hash && flag.length == i+1 &&
                   (*this)[flag.node].param->match(arg)) found.push_back(flag.node);
            }
        }
        //parameters can have several matching flags
        if(!std::is_sorted(found.begin(), found.end())) {
            std::sort(found.begin(), found.end());
        }
        found.erase(std::unique(found.begin(), found.end()), found.end());
        return found;
    }

private:
    //-----------------------------------------------------
    // Hashes can be extended character by character, so that all flags that
    // are a prefix of an argument can be found in one pass over the argument.
    // Upper and lower case letters have the same hash (=> 'nocase').
    //-----------------------------------------------------
    using hash_t = std::uint_least32_t;

    struct flag_entry {
        hash_t hash;
        index_t node;
        arg_string::size_type length;
        int next;  //next flag in same bucket or -1
    };

    static hash_t hash_seed() noexcept { return 2166136261u; }

    static hash_t extended_hash(hash_t h, arg_string::value_type c) noexcept {
        return ((h ^ static_cast<unsigned char>(str::ascii_lower(c)))
                * 16777619u) & 0xFFFFFFFFu;
    }

    std::size_t bucket(hash_t h) const noexcept {
        return std::size_t(h ^ (h >> 15)) & (buckets_.size() - 1);
    }

    void index_flags()
    {
        for(index_t n = 0; n < size(); ++n) {
            const auto p = (*this)[n].param;
            if(!p) continue;
            for(const auto& f : p->flags()) {
                auto hash = hash_seed();
                for(auto c : f) hash = extended_hash(hash, c);
                flags_.push_back(flag_entry{hash, n, f.size(), -1});
                longestFlag_ = (std::max)(longestFlag_, f.size());
            }
        }
        //number of buckets must be a power of 2
        std::size_t n = 8;
        while(n < 2 * flags_.size()) n *= 2;
        buckets_.assign(n, -1);
        //flags within a bucket are in ascending order
        for(auto i = int(flags_.size()) - 1; i >= 0; --i) {
            auto& f = flags_[std::size_t(i)];
            auto& first = buckets_[bucket(f.hash)];
            f.next = first;
            first = i;
        }
    }

    //-----------------------------------------------------
    index_t add(const pattern* ptr, const parameter* param, const group* grp,
                index_t parent, int position, bool inRepeatGroup)
    {
        const auto idx = size();
        nodes_.emplace_back();
        {
            auto& n = nodes_.back();
            n.ptr = ptr;
            n.param = param;
            n.grp = grp;
            n.parent = parent;
            n.position = position;
            n.depth = parent < 0 ? 0 : (*this)[parent].depth + 1;
            n.inRepeatGroup = inRepeatGroup;
            n.joinable = (grp && grp->joinable()) ||
                         (parent >= 0 && (*this)[parent].joinable);
        }

        if(param) {
            auto& n = nodes_.back();
            n.blocking = param->blocking();
            n.repeatable = param->repeatable();
            n.minRepeat = param->repeat_min();
            n.maxRepeat = param->repeat_max();
            n.needed = param->required();
            n.catchAll = param->flags().empty() && !param->blocking() &&
                         !param->required() && param->repeatable();
            if(param->flags().empty()) {
                values_.push_back(idx);
                n.offersValues = n.maxRepeat > 0;
            }
            if(param->greedy()) anyGreedy_ = true;
            if(n.blocking && n.needed) anyBarrier_ = true;
        }
        else {
            if(grp->joinable()) joinableGroups_.push_back(idx);
            std::vector<index_t> children;
            children.reserve(grp->size());
            for(const auto& c : *grp) {
                children.push_back(add(&c,
                    c.is_param() ? &c.as_param() : nullptr,
                    c.is_group() ? &c.as_group() : nullptr,
                    idx, int(children.size()),
                    inRepeatGroup || grp->repeatable()));
            }
            init_group(idx, std::move(children));
        }

        nodes_[std::size_t(idx)].end = size();
        return idx;
    }

    //-----------------------------------------------------
    void init_group(index_t idx, std::vector<index_t> children)
    {
        auto& n = nodes_[std::size_t(idx)];
        n.repeatable = n.grp->repeatable();
        n.exclusive = n.grp->exclusive();
        n.children = std::move(children);
        n.blocking = n.grp->blocking();
        if(n.children.empty()) return;

        const auto needed = [this](index_t c) { return (*this)[c].needed; };
        const auto blocking = [this](index_t c) { return (*this)[c].blocking; };
        const auto first = n.children.begin();
        const auto last = n.children.end();

        if(n.exclusive) {
            n.needed = std::all_of(first, last, needed);
        }
        else {
            n.optionLed = is_option_led(*n.grp);
            n.needed = !n.optionLed && std::any_of(first, last, needed);
            n.strictSequence = std::all_of(first, last, blocking);
            //sequences of positional values are positional as a whole
            if(n.strictSequence && !starts_with_flag(n.grp->front())) {
                n.blocking = true;
            }
        }

        int barrier = int(n.children.size());
        for(int i = barrier - 1; i >= 0; --i) {
            auto& c = nodes_[std::size_t(n.children[std::size_t(i)])];
            if(c.blocking && c.needed) barrier = i;
            c.nextBarrier = barrier;
        }

        const auto offersValues = [this](index_t c) { return (*this)[c].offersValues; };
        if(n.exclusive) {
            n.offersValues = std::any_of(first, last, offersValues);
        }
        else if(n.optionLed) {
            n.offersValues = offersValues(*first);
        }
        else {
            n.offersValues = std::any_of(first,
                barrier < int(n.children.size()) ? first + barrier + 1 : last,
                offersValues);
        }
    }

    std::vector<node> nodes_;
    std::vector<index_t> values_;
    std::vector<index_t> joinableGroups_;
    std::vector<flag_entry> flags_;
    std::vector<int> buckets_;
    arg_string::size_type longestFlag_ = 0;
    bool anyGreedy_ = false;
    bool anyBarrier_ = false;
};



/*************************************************************************//**
 *
 * @brief one possible interpretation of all arguments processed so far
 *
 * @details only stores nodes that were affected by any argument;
 *          that makes copying and comparing cheap, even for large interfaces
 *
 *****************************************************************************/
struct parser_state
{
    struct node_state {
        int node = -1;
        //sequence: last matched positional child, alternatives: chosen child
        int pos = -1;
        //at least one parameter in here was matched (in current repeat cycle)
        bool hit = false;
        //parameters: number of matches in current repeat cycle;
        //not increased further, if that wouldn't make any difference
        int count = 0;
        //optional positional parameter was left out
        bool skipped = false;
        //sequence or repeatable positional parameter was left
        //and cannot be continued
        bool closed = false;
        //first recorded event of current repeat cycle
        int firstEvent = -1;
        arg_index lastArg = 0;

        bool same_position(const node_state& o) const noexcept {
            return node == o.node && pos == o.pos && hit == o.hit &&
                   count == o.count && skipped == o.skipped && closed == o.closed;
        }
    };

    using node_states = std::vector<node_state>;
    using const_iterator = node_states::const_iterator;

    node_states nodes;   //affected nodes in ascending order
    int lastEvent = -1;  //last element of event chain
    int lastMatch = 0;   //node that was matched most recently
    int errors = 0;
    bool stuck = false;  //required positional parameter can't be matched

    /** @brief position of first affected node with index >= n */
    const_iterator lower_bound(int n) const {
        return std::lower_bound(nodes.begin(), nodes.end(), n,
            [](const node_state& s, int i) { return s.node < i; });
    }

    /** @brief read access to state of node 'n' */
    const node_state& operator [] (int n) const {
        const auto it = lower_bound(n);
        return it != nodes.end() && it->node == n ? *it : unaffected();
    }

    /** @brief write access to state of node 'n'; invalidates references */
    node_state& at(int n) {
        const auto it = nodes.begin() + (lower_bound(n) - nodes.cbegin());
        if(it != nodes.end() && it->node == n) return *it;
        node_state s;
        s.node = n;
        return *nodes.insert(it, s);
    }

    /** @brief resets nodes in index range [first,last) */
    void reset(int first, int last) {
        nodes.erase(nodes.begin() + (lower_bound(first) - nodes.cbegin()),
                    nodes.begin() + (lower_bound(last) - nodes.cbegin()));
    }

    static const node_state& unaffected() {
        static const node_state s{};
        return s;
    }

    bool equivalent(const parser_state& o) const {
        return errors == o.errors && stuck == o.stuck &&
            lastMatch == o.lastMatch && nodes.size() == o.nodes.size() &&
            std::equal(nodes.begin(), nodes.end(), o.nodes.begin(),
                [](const node_state& a, const node_state& b) {
                    return a.same_position(b);
                });
    }

    /** @brief equivalent states have the same hash */
    std::size_t hash() const noexcept {
        auto h = std::size_t(lastMatch) * 31u + std::size_t(errors);
        for(const auto& n : nodes) {
            const auto x = (std::size_t(n.node) * 31u + std::size_t(n.pos + 1)) * 31u +
                           std::size_t(n.count) * 8u + (n.hit ? 4u : 0u) +
                           (n.skipped ? 2u : 0u) + (n.closed ? 1u : 0u);
            h = (h ^ x) * 16777619u;
            h ^= h >> 15;
        }
        return h;
    }
};



/*************************************************************************//**
 *
 * @brief sequence of parser states without equivalent ones
 *
 *****************************************************************************/
class parser_states
{
public:
    using const_iterator = std::vector<parser_state>::const_iterator;

    /** @brief appends state, if there is no equivalent one */
    bool insert(parser_state s) {
        const auto h = s.hash();
        if(find(s, h) >= 0) return false;
        states_.push_back(std::move(s));
        hashes_.push_back(h);
        next_.push_back(-1);
        if(states_.size() > buckets_.size()) {
            rehash();
        } else {
            link(int(states_.size()) - 1);
        }
        return true;
    }

    bool contains(const parser_state& s) const {
        return !states_.empty() && find(s, s.hash()) >= 0;
    }

    bool empty() const noexcept { return states_.empty(); }
    std::size_t size() const noexcept { return states_.size(); }

    const parser_state& operator [] (std::size_t i) const { return states_[i]; }
    const parser_state& front() const { return states_.front(); }

    const_iterator begin() const noexcept { return states_.begin(); }
    const_iterator end() const noexcept { return states_.end(); }

    /** @brief gives up all states */
    std::vector<parser_state> release() { return std::move(states_); }

private:
    int find(const parser_state& s, std::size_t h) const {
        if(buckets_.empty()) return -1;
        auto i = buckets_[h & (buckets_.size() - 1)];
        while(i >= 0 && !(hashes_[std::size_t(i)] == h &&
                          states_[std::size_t(i)].equivalent(s)))
        {
            i = next_[std::size_t(i)];
        }
        return i;
    }

    void link(int i) {
        auto& first = buckets_[hashes_[std::size_t(i)] & (buckets_.size() - 1)];
        next_[std::size_t(i)] = first;
        first = i;
    }

    void rehash() {
        //number of buckets must be a power of 2
        const auto n = buckets_.empty() ? std::size_t(4) : 4 * buckets_.size();
        buckets_.assign(n, -1);
        for(int i = 0; i < int(states_.size()); ++i) link(i);
    }

    std::vector<parser_state> states_;
    std::vector<std::size_t> hashes_;
    std::vector<int> next_;     //next state in same bucket or -1
    std::vector<int> buckets_;  //first state in bucket or -1
};

} //namespace detail






/***************************************************************//**
 *
 * @brief default command line arguments parser
 *
 * @details Keeps track of all possible interpretations of the arguments
 *          processed so far. Interpretations are ordered by preference.
 *          If an argument can't be matched without violating a rule, the
 *          violation is recorded and parsing continues.
 *
 *******************************************************************/
class parser
{
public:
    using dfs_traverser = group::depth_first_traverser;


    /*****************************************************//**
     * @brief arg -> parameter mapping
     *********************************************************/
    class arg_mapping {
    public:
        friend class parser;

        explicit
        arg_mapping(arg_index idx, arg_string s,
                    const dfs_traverser& match)
        :
            index_{idx}, arg_{std::move(s)},
            param_{match && match->is_param() ? &(match->as_param()) : nullptr},
            inRepeatGroup_{match.innermost_repeat_group() != nullptr}
        {}

        explicit
        arg_mapping(arg_index idx, arg_string s) :
            index_{idx}, arg_{std::move(s)}
        {}

        arg_index index() const noexcept { return index_; }
        const arg_string& arg() const noexcept { return arg_; }

        const parameter* param() const noexcept { return param_; }

        std::size_t repeat() const noexcept { return repeat_; }

        bool blocked() const noexcept { return blocked_; }
        bool conflict() const noexcept { return conflict_; }

        bool bad_repeat() const noexcept {
            if(!param()) return false;
            return repeat_ > 0 && !inRepeatGroup_ &&
                   repeat_ >= std::size_t(param()->repeat_max());
        }

        bool any_error() const noexcept {
            return !param() || blocked() || conflict() || bad_repeat();
        }

    private:
        arg_index index_;
        arg_string arg_;
        const parameter* param_ = nullptr;
        std::size_t repeat_ = 0;
        bool inRepeatGroup_ = false;
        bool blocked_ = false;
        bool conflict_ = false;
    };

    /*****************************************************//**
     * @brief references a non-matched, required parameter
     *********************************************************/
    class missing_event {
    public:
        explicit
        missing_event(const parameter* p, arg_index after):
            param_{p}, aftIndex_{after}
        {}

        const parameter* param() const noexcept { return param_; }

        arg_index after_index() const noexcept { return aftIndex_; }

    private:
        const parameter* param_;
        arg_index aftIndex_;
    };

    //-----------------------------------------------------
    using missing_events = std::vector<missing_event>;
    using arg_mappings   = std::vector<arg_mapping>;


    //---------------------------------------------------------------
    /** @brief initializes parser with a command line interface
     *  @param offset = argument index offset used for reports
     * */
    explicit
    parser(const group& root, arg_index offset = 0):
        nodes_{root}, events_{}, states_(1), numPreferred_{states_.size()},
        index_{offset-1}, firstIndex_{offset-1}, eaten_{0},
        joinPrefixes_{}, args_{}, argsValid_{true}
    {}


    //---------------------------------------------------------------
    /** @brief processes one command line argument */
    bool operator() (const arg_string& arg)
    {
        ++eaten_;
        ++index_;
        argsValid_ = false;

        const auto flags = nodes_.flags_matching(arg);
        if(try_match(arg, flags)) return true;

        blocked_joined joined;
        for(auto& s : states_) {
            if(!try_match_blocked(s, arg, flags, joined)) add_nomatch(s, arg);
        }
        return false;
    }


    //---------------------------------------------------------------
    /** @brief returns range of argument -> parameter mappings */
    const arg_mappings& args() const {
        if(!argsValid_) {
            args_ = make_mappings(best_state());
            argsValid_ = true;
        }
        return args_;
    }

    /** @brief returns list of missing events */
    missing_events missed() const {
        const auto& s = best_state();
        missing_events misses;
        for(auto i : event_chain(s)) {
            const auto& e = events_[i];
            if(e.missing) misses.emplace_back(nodes_[e.node].param, e.index);
        }
        for(const auto& m : missing_in(s, 0)) {
            misses.emplace_back(nodes_[m.node].param, m.index);
        }
        return misses;
    }

    /** @brief returns number of processed command line arguments */
    arg_index parse_count() const noexcept { return eaten_; }

    /** @brief returns false if previously processed command line arguments
     *         lead to an invalid / inconsistent parsing result
     */
    bool valid() const noexcept {
        return std::any_of(states_.begin(), states_.end(),
            [](const state& s) { return s.errors < 1; });
    }

    /** @brief returns false if previously processed command line arguments
     *         lead to an invalid / inconsistent parsing result
     */
    explicit operator bool() const noexcept { return valid(); }


private:
    //---------------------------------------------------------------
    using state = detail::parser_state;
    using states = detail::parser_states;

    /** @brief something that happened during parsing;
     *         each state refers to the last element of a chain of events */
    struct event {
        int previous = -1;
        int node = -1;            // <0: argument could not be matched
        arg_index index = 0;
        arg_string arg;
        bool missing = false;
        bool blocked = false;
        bool conflict = false;
        std::vector<int> conflictsWith;  //events that are in conflict, too
    };

    /** @brief parameter that can be reached from a parser state */
    struct candidate {
        int node;
        int restart;    //repeat group that has to start a new cycle or -1
        int violation;  //reachable, but only with an error; 0 if clean
        int closeness;  //depth of common ancestor with last match
    };
    using candidates = std::vector<candidate>;

    struct missing_param {
        int node;
        arg_index index;
    };

    //kinds of errors, less severe ones are preferred
    enum tier : int { clean = 0, incomplete = 1, forbidden = 2 };

    enum : std::size_t { max_states = 256, max_join_steps = 20000,
                          more_join_steps = 2000 };

    enum : std::size_t { min_steps_before_suffix_check = 128,
                          max_suffix_checks = 4096 };


    //---------------------------------------------------------------
    // selection of reachable parameters
    //---------------------------------------------------------------

    using node_list = std::vector<int>;

    /** @brief determines which of the reachable parameters are of interest;
     *         allows to skip most parts of large interfaces */
    struct selection {
        const node_list* flags;  //parameters with flags; nullptr: all
        bool values;             //parameters without flags
        int maxViolation;
        int first;               //range of nodes
        int last;
        bool onlyFirst;          //stop after first parameter

        bool done(const candidates& found) const noexcept {
            return onlyFirst && !found.empty();
        }

        bool contains(int from, int to) const noexcept {
            return from < last && to > first;
        }
    };

    selection select(const node_list& flags, bool values, int maxViolation) const {
        return selection{&flags, values, maxViolation, 0, nodes_.size(), false};
    }

    //-----------------------------------------------------
    /** @brief gathers selected parameters in subtree 'n' that can match next */
    void gather(const state& s, const selection& sel, int n, bool fresh,
                int restart, int violation, candidates& out) const
    {
        const auto& node = nodes_[n];
        const auto& ns = fresh ? state::unaffected() : s[n];

        if(violation > sel.maxViolation) return;
        if(ns.skipped) return;
        if(ns.closed && node.blocking) return;

        if(node.param) {
            if(node.maxRepeat < 1) return;
            if(is_exhausted(ns, n)) {
                if(node.blocking || node.inRepeatGroup) return;
                violation = forbidden; //bad repeat
                if(violation > sel.maxViolation) return;
            }
            out.push_back(candidate{n, restart, violation, 0});
            return;
        }

        gather_children(s, sel, n, fresh, restart, violation, out);

        if(ns.hit && !sel.done(out)) {
            if(node.repeatable) {
                gather_children(s, sel, n, true, n,
                                worst(violation, is_incomplete(s, n)
                                                 ? incomplete : clean), out);
            }
            else if(n > 0 && node.strictSequence && !node.blocking &&
                    !node.inRepeatGroup && sel.maxViolation >= forbidden)
            {
                //only parameters that matched before can be a bad repeat
                candidates again;
                auto all = sel;
                all.onlyFirst = false;
                gather_children(s, all, n, true, n, forbidden, again);
                for(const auto& c : again) {
                    if(s[c.node].hit) out.push_back(c);
                }
            }
        }
    }

    //-----------------------------------------------------
    void gather_children(const state& s, const selection& sel, int n, bool fresh,
                         int restart, int violation, candidates& out) const
    {
        const auto& node = nodes_[n];
        if(node.children.empty()) return;

        const auto& ns = fresh ? state::unaffected() : s[n];
        if(ns.closed) return;

        //range of children that can be reached
        int first = 0;
        int last = int(node.children.size());

        if(node.exclusive) {
            if(ns.hit) {
                const auto chosen = node.children[std::size_t(ns.pos)];
                if(sel.maxViolation < forbidden || is_positional_match(s, chosen)) {
                    first = ns.pos;
                    last = first + 1;
                }
            }
        }
        else if(node.optionLed && !ns.hit) {
            last = 1;
        }
        else {
            //nothing behind a required positional parameter
            //can match until it has matched
            if(ns.pos >= 0) {
                first = ns.pos;
                const auto c = node.children[std::size_t(first)];
                if(nodes_[c].blocking && is_incomplete(s, c)) last = first + 1;
            }
            const auto next = ns.pos + 1;
            if(next < last) {
                const auto barrier =
                    nodes_[node.children[std::size_t(next)]].nextBarrier;
                if(barrier < last) last = barrier + 1;
            }
        }

        const auto visit = [&](int c) {
            const auto& child = nodes_[c];
            //conflicting alternative
            const bool conflict = node.exclusive && ns.hit &&
                                  child.position != ns.pos;
            if(conflict && child.blocking) return;
            gather(s, sel, c, fresh, restart, conflict ? forbidden : violation, out);
        };

        if(sel.flags && !sel.values) {
            //only visit children that contain selected parameters
            auto i = std::lower_bound(sel.flags->begin(), sel.flags->end(),
                (std::max)(sel.first, node.children[std::size_t(first)]));

            while(i != sel.flags->end() && *i < node.end && *i < sel.last) {
                const auto c = nodes_.child_towards(n, *i);
                if(nodes_[c].position >= last) return;
                visit(c);
                i = std::lower_bound(i, sel.flags->end(), nodes_[c].end);
            }
            return;
        }

        auto affected = fresh ? s.nodes.end()
                              : s.lower_bound(node.children[std::size_t(first)]);
        auto flag = sel.flags ? sel.flags->begin() : node_list::const_iterator{};

        for(int i = first; i < last; ++i) {
            const auto c = node.children[std::size_t(i)];
            const auto& child = nodes_[c];
            if(!sel.contains(c, child.end)) continue;

            if(sel.flags && !child.offersValues) {
                while(affected != s.nodes.end() && affected->node < c) ++affected;
                if(affected == s.nodes.end() || affected->node >= child.end) {
                    flag = std::lower_bound(flag, sel.flags->end(), c);
                    if(flag == sel.flags->end() || *flag >= child.end) continue;
                }
            }
            visit(c);
            if(sel.done(out)) return;
        }
    }

    //-----------------------------------------------------
    static int worst(int a, int b) noexcept { return a > b ? a : b; }

    //-----------------------------------------------------
    candidates reachable_params(const state& s, const selection& sel,
                                int root = 0) const
    {
        candidates all;
        if(s.stuck) return all;
        gather(s, sel, root, false, -1, clean, all);
        if(all.empty()) return all;

        mark_incomplete(s, all);

        //prefer parameters that are close to the last match
        if(all.size() > 1) {
            for(auto& c : all) {
                c.closeness = nodes_.common_depth(c.node, s.lastMatch);
            }
            const auto closer = [](const candidate& a, const candidate& b) {
                return a.closeness > b.closeness;
            };
            if(!std::is_sorted(all.begin(), all.end(), closer)) {
                std::stable_sort(all.begin(), all.end(), closer);
            }
        }
        return all;
    }

    //-----------------------------------------------------
    /** @brief the reachable parameter that is closest to the last match */
    candidates closest_param(const state& s) const
    {
        candidates found;
        if(s.stuck) return found;

        //search in innermost group first
        for(int g = s.lastMatch > 0 ? nodes_[s.lastMatch].parent : 0;
            g >= 0 && found.empty(); g = nodes_[g].parent)
        {
            gather(s, selection{nullptr, true, forbidden, g, nodes_[g].end, true},
                   0, false, -1, clean, found);
        }
        if(!found.empty()) {
            found.erase(found.begin() + 1, found.end());
            mark_incomplete(s, found);
        }
        return found;
    }

    //-----------------------------------------------------
    /** @brief marks candidates that would leave an incomplete sequence */
    void mark_incomplete(const state& s, candidates& all) const
    {
        for(const auto& ns : s.nodes) {
            if(nodes_[ns.node].exclusive || ns.pos < 0 || ns.closed) continue;
            bool checked = false;
            for(auto& c : all) {
                if(c.violation >= incomplete || !leaves_sequence(ns, c)) continue;
                if(!checked && !is_incomplete(s, ns.node)) break;
                checked = true;
                c.violation = incomplete;
            }
        }
    }

    //-----------------------------------------------------
    /** @brief true, if sequence that was started must not be continued
     *         after matching candidate */
    bool leaves_sequence(const state::node_state& seq, const candidate& c) const
    {
        return !nodes_[seq.node].exclusive && seq.pos >= 0 && !seq.closed &&
               !nodes_.is_inside(c.node, seq.node) &&
               !(c.restart >= 0 && nodes_.is_inside(seq.node, c.restart));
    }


    //---------------------------------------------------------------
    // missing parameters
    //---------------------------------------------------------------
    /**
     * @brief finds required, but unmatched parameters in subtree 'n'
     * @param out  optional output
     * @return true, if anything is missing
     */
    bool find_missing(const state& s, int n, arg_index after,
                      std::vector<missing_param>* out) const
    {
        const auto& node = nodes_[n];
        const auto& ns = s[n];

        if(!ns.hit && !node.needed) return false;

        if(node.param) {
            if(ns.hit) {
                if(ns.count >= node.minRepeat) return false;
                after = ns.lastArg;
            }
            if(out) out->push_back(missing_param{n, after});
            return true;
        }

        if(ns.closed) return false;
        if(ns.hit && n > 0) after = ns.lastArg;

        bool any = false;
        auto affected = s.lower_bound(n + 1);
        for(auto c : node.children) {
            while(affected != s.nodes.end() && affected->node < c) ++affected;
            if(!nodes_[c].needed &&
               (affected == s.nodes.end() || affected->node != c)) continue;
            if(node.exclusive && ns.hit && nodes_[c].position != ns.pos) continue;
            if(find_missing(s, c, after, out)) {
                if(!out) return true;
                any = true;
            }
        }
        return any;
    }

    bool is_incomplete(const state& s, int n) const {
        return find_missing(s, n, firstIndex_, nullptr);
    }

    std::vector<missing_param> missing_in(const state& s, int n) const {
        std::vector<missing_param> misses;
        find_missing(s, n, firstIndex_, &misses);
        return misses;
    }


    //---------------------------------------------------------------
    // state transitions
    //---------------------------------------------------------------
    void record(state& s, event e)
    {
        e.previous = s.lastEvent;
        s.lastEvent = int(events_.size());
        events_.push_back(std::move(e));
    }

    //-----------------------------------------------------
    void record_missing_in(state& s, int n)
    {
        for(const auto& m : missing_in(s, n)) {
            event e;
            e.node = m.node;
            e.index = m.index;
            e.missing = true;
            record(s, std::move(e));
            ++s.errors;
        }
    }

    //-----------------------------------------------------
    /** @brief true, if parameter 'n' can be the first match in 'ancestor' */
    bool can_be_first(int n, int ancestor) const
    {
        for(int child = n; child != ancestor; child = nodes_[child].parent) {
            const auto& parent = nodes_[nodes_[child].parent];
            if(parent.exclusive) continue;
            for(auto c : parent.children) {
                if(c == child) break;
                if(parent.optionLed) return false;
                if(nodes_[c].blocking && nodes_[c].needed) return false;
            }
        }
        return true;
    }

    //-----------------------------------------------------
    /** @brief finds events which matched another alternative of the
     *         same exclusive group in the same repeat cycle */
    void find_conflicts(const state& s, int n, event& e) const
    {
        for(int child = n, p = nodes_[n].parent; p >= 0;
            child = p, p = nodes_[p].parent)
        {
            if(!nodes_[p].exclusive || !s[p].hit ||
               s[p].pos == nodes_[child].position) continue;

            //parameters that can't be first in the other alternative
            //are just not reachable
            if(!can_be_first(n, child)) continue;

            e.conflict = true;
            for(int i = s.lastEvent; i >= 0 && i >= s[p].firstEvent;
                i = events_[std::size_t(i)].previous)
            {
                const auto& o = events_[std::size_t(i)];
                if(o.node >= 0 && !o.missing && !o.blocked &&
                   nodes_.is_inside(o.node, p) &&
                   !nodes_.is_inside(o.node, child))
                {
                    e.conflictsWith.push_back(i);
                }
            }
        }
    }

    //-----------------------------------------------------
    state after_match(state s, const candidate& c, const arg_string& arg)
    {
        if(c.restart >= 0) {
            record_missing_in(s, c.restart);
            s.reset(c.restart, nodes_[c.restart].end);
        }

        for(auto& ns : s.nodes) {
            if(leaves_sequence(ns, c)) {
                record_missing_in(s, ns.node);
                ns.closed = true;
            }
        }

        event e;
        e.node = c.node;
        e.index = index_;
        e.arg = arg;
        find_conflicts(s, c.node, e);
        if(e.conflict || is_exhausted(s[c.node], c.node) ||
           (c.restart >= 0 && !nodes_[c.restart].repeatable))
        {
            ++s.errors;
        }
        record(s, std::move(e));

        for(int child = c.node; child >= 0; child = nodes_[child].parent) {
            auto& cs = s.at(child);
            if(!cs.hit) cs.firstEvent = s.lastEvent;
            cs.hit = true;
            cs.lastArg = index_;
            const auto p = nodes_[child].parent;
            if(p >= 0) advance(s, p, nodes_[child].position);
        }
        const auto& node = nodes_[c.node];
        const bool unlimited = node.param->repeat_unlimited();
        auto& count = s.at(c.node).count;
        if(count < (unlimited ? node.minRepeat : node.maxRepeat)) ++count;

        s.lastMatch = c.node;
        return s;
    }

    /** @brief true, if parameter must not match again in this repeat cycle */
    bool is_exhausted(const state::node_state& ns, int n) const
    {
        return ns.hit && !nodes_[n].param->repeat_unlimited() &&
               ns.count >= nodes_[n].maxRepeat;
    }

    //-----------------------------------------------------
    /** @brief groups of alternatives can contain positional and
     *         non-positional parameters => depends on chosen alternative */
    bool is_positional_match(const state& s, int n) const
    {
        const auto& node = nodes_[n];
        if(node.blocking) return true;
        if(!node.exclusive || s[n].pos < 0) return false;
        return is_positional_match(s, node.children[std::size_t(s[n].pos)]);
    }

    //-----------------------------------------------------
    void advance(state& s, int parent, int position) const
    {
        const auto& node = nodes_[parent];
        const auto pos = s[parent].pos;

        if(node.exclusive) {
            if(pos < 0) s.at(parent).pos = position;
        }
        else if(is_positional_match(s, node.children[std::size_t(position)])) {
            s.at(parent).pos = position;
        }
        else {
            //positional parameters must not match after subsequent ones
            if(pos >= 0 && pos < position) {
                s.at(node.children[std::size_t(pos)]).closed = true;
            }
            //optional positional parameters can be left out
            for(int i = pos + 1; i < position; ++i) {
                const auto c = node.children[std::size_t(i)];
                if(nodes_[c].blocking && !s[c].hit) s.at(c).skipped = true;
            }
        }
    }

    //-----------------------------------------------------
    void add_nomatch(state& s, const arg_string& arg)
    {
        //skipping of required positional parameters is not allowed
        if(nodes_.any_barrier()) {
            const auto next = closest_param(s);
            if(!next.empty()) {
                const auto& n = nodes_[next.front().node];
                if(n.blocking && n.needed && !s[next.front().node].hit) s.stuck = true;
            }
        }
        event e;
        e.index = index_;
        e.arg = arg;
        record(s, std::move(e));
        ++s.errors;
    }


    //---------------------------------------------------------------
    // matching
    //---------------------------------------------------------------
    static bool matches_fully(const parameter& p, const arg_string& arg)
    {
        const auto m = p.match(arg);
        return m && m.length() == arg.size();
    }

    /** @brief returns length of non-empty match at the beginning of 'arg' */
    static arg_string::size_type
    prefix_match_length(const parameter& p, const arg_string& arg)
    {
        const auto m = p.match(arg);
        return m.prefix() ? (std::min)(m.length(), arg.size()) : 0;
    }

    static bool is_flag(const parameter& p) { return !p.flags().empty(); }

    //---------------------------------------------------------------
    /** @brief matches for one argument, in order of preference */
    struct match_results {
        states primary;
        states fallback;  //additional ways to split joined flags
        //search effort is shared by all states, so that many states
        //can't multiply it; indices: flags only, tier
        std::size_t joinSteps[2][3] = {
            {max_join_steps, max_join_steps, max_join_steps},
            {max_join_steps, max_join_steps, max_join_steps}
        };

        bool empty() const noexcept {
            return primary.empty() && fallback.empty();
        }

        std::vector<state> release() {
            if(primary.empty()) return fallback.release();
            for(auto& s : fallback.release()) {
                if(is_full(primary)) break;
                primary.insert(std::move(s));
            }
            return primary.release();
        }
    };

    /** @brief a transition from each state that can match the argument */
    bool try_match(const arg_string& arg, const node_list& flags)
    {
        match_results next;
        if(numPreferred_ > 0) {
            match_range(arg, flags, 0, numPreferred_, next);
        }
        const auto preferred = next.primary.size();

        //a flag in another split must not suppress a preferred value match
        for(auto i = numPreferred_; i < states_.size(); ++i) {
            if(is_full(next.primary)) break;
            match_range(arg, flags, i, i+1, next);
        }

        if(next.empty()) return false;
        states_ = next.release();
        numPreferred_ = states_.size() == 1 ? 1 : preferred;
        return true;
    }

    //-----------------------------------------------------
    /** @brief find the highest priority matches among states [first,last) */
    void match_range(const arg_string& arg, const node_list& flags,
                     std::size_t first, std::size_t last, match_results& next)
    {
        if(nodes_.any_greedy() &&
           try_match_greedy(arg, first, last, next.primary)) return;

        //reachable parameters are only determined if they are needed
        struct reachable_set {
            std::vector<candidates> params;
            int maxViolation = -1;
        };
        reachable_set flagged, any;

        using matching = bool (parser::*)(const state&, const candidates&,
            const arg_string&, const node_list&, tier, match_results&);

        const matching kinds[6] = {
            //try flags first (alone, joinable or strict sequence)
            &parser::match_single<true>,
            &parser::match_joined<true>,
            &parser::match_sequence<true>,
            //try value params (alone or strict sequence)
            &parser::match_single<false>,
            &parser::match_sequence<false>,
            //try joinable params + values in any order
            &parser::match_joined<false>
        };

        const auto try_kind = [&](int kind, tier t) {
            const bool flagsOnly = kind < 3;
            if(flagsOnly && flags.empty()) return false;

            auto& reachable = flagsOnly ? flagged : any;
            if(reachable.maxViolation < t) {
                //forbidden matches are rarely needed, but expensive to find
                reachable.maxViolation = t < forbidden ? incomplete : forbidden;
                const auto sel = select(flags, !flagsOnly, reachable.maxViolation);
                reachable.params.clear();
                reachable.params.reserve(last - first);
                for(auto i = first; i < last; ++i) {
                    reachable.params.push_back(reachable_params(states_[i], sel));
                }
            }
            //a duplicate match still rules out lower priorities
            bool matched = false;
            for(auto i = first; i < last && !is_full(next.primary); ++i) {
                const auto& params = reachable.params[i-first];
                if(params.empty()) continue;
                if((this->*kinds[kind])(states_[i], params, arg, flags, t, next)) {
                    matched = true;
                }
            }
            return matched;
        };

        for(int i = 0; i < 6; ++i) {
            if(try_kind(i, clean)) return;
            if(try_kind(i, incomplete)) return;
            //repeated or conflicting flags must not be mistaken for values
            if(i < 2 && try_kind(i, forbidden)) return;
        }
        for(int i = 2; i < 6; ++i) {
            if(try_kind(i, forbidden)) return;
        }
    }

    //-----------------------------------------------------
    /** @brief match greedy parameters before everything else */
    bool try_match_greedy(const arg_string& arg, std::size_t first,
                          std::size_t last, states& next)
    {
        bool matched = false;
        for(auto i = first; i < last; ++i) {
            const auto& s = states_[i];
            const auto reachable = closest_param(s);
            if(reachable.empty()) continue;
            const auto& c = reachable.front();
            const auto& n = nodes_[c.node];
            if(!c.violation && n.blocking && n.param->greedy() &&
               matches_fully(*n.param, arg))
            {
                const auto firstEvent = events_.size();
                add_state(next, after_match(s, c, arg), firstEvent);
                matched = true;
            }
        }
        return matched;
    }

    //-----------------------------------------------------
    static bool is_full(const states& all) noexcept {
        return all.size() >= max_states;
    }

    //-----------------------------------------------------
    /** @param firstEvent  first event that is only used by the new state */
    void add_state(states& all, state s, std::size_t firstEvent)
    {
        if(is_full(all) || !all.insert(std::move(s))) forget_events(firstEvent);
    }

    void forget_events(std::size_t first) {
        events_.erase(events_.begin() +
                      std::vector<event>::difference_type(first), events_.end());
    }

    static bool in_tier(const candidate& c, tier t) noexcept {
        return c.violation == t;
    }

    //-----------------------------------------------------
    /** @brief match whole argument with single parameter */
    template<bool flags>
    bool match_single(const state& s, const candidates& reachable,
                      const arg_string& arg, const node_list&, tier t,
                      match_results& next)
    {
        bool anyMatch = false;
        for(int catchAll = 0; catchAll < 2 && !anyMatch; ++catchAll) {
            for(const auto& c : reachable) {
                const auto& n = nodes_[c.node];
                if(in_tier(c,t) && is_flag(*n.param) == flags &&
                   n.catchAll == bool(catchAll) && matches_fully(*n.param, arg))
                {
                    anyMatch = true;
                    const auto firstEvent = events_.size();
                    add_state(next.primary, after_match(s, c, arg), firstEvent);
                    //one error is enough
                    if(t != clean || is_full(next.primary)) return true;
                }
            }
        }
        return anyMatch;
    }

    //-----------------------------------------------------
    /** @brief remaining part of an argument; doesn't store any text,
     *         because there can be as many suffixes as characters */
    struct arg_suffix {
        arg_string::size_type begin;
        bool prefixed;  //common flag prefix has to be prepended

        std::size_t id() const noexcept { return 2 * begin + (prefixed ? 1 : 0); }
    };

    /** @brief keeps track of a search for a concatenation of parameters */
    class search {
    public:
        explicit search(std::size_t steps = max_join_steps) noexcept :
            steps_{steps}
        {}

        std::size_t steps_left() const noexcept { return steps_; }

        /** @brief limits effort, returns false if limit is reached */
        bool next_step() noexcept {
            if(steps_ < 1) return false;
            --steps_;
            return true;
        }

        /** @brief true if this suffix was already tried from this state */
        bool visited(const state& s, const arg_suffix& rest) const {
            const auto i = rest.id();
            return i < index_.size() && index_[i] >= 0 &&
                   visited_[std::size_t(index_[i])].contains(s);
        }

        void remember(const state& s, const arg_suffix& rest, std::size_t choices) {
            //only branches can reach the same state and suffix twice
            if(choices == 1 && visited_.empty()) return;
            const auto i = rest.id();
            if(i >= index_.size()) index_.resize((std::max)(i + 1, 2 * index_.size()), -1);
            if(index_[i] < 0) {
                index_[i] = int(visited_.size());
                visited_.emplace_back();
            }
            visited_[std::size_t(index_[i])].insert(s);
        }

    private:
        std::size_t steps_;
        std::vector<int> index_;       //suffix id -> visited states or -1
        std::vector<states> visited_;
    };

    //-----------------------------------------------------
    struct partial_match {
        candidate cand;
        arg_string::size_type length;
    };

    /** @brief parameters that match beginning of argument, longest first */
    template<class Predicate>
    std::vector<partial_match>
    prefix_matches(const candidates& reachable, const arg_string& arg,
                   Predicate&& accept) const
    {
        std::vector<partial_match> all;
        for(const auto& c : reachable) {
            if(accept(c)) {
                const auto len = prefix_match_length(*nodes_[c.node].param, arg);
                if(len > 0) all.push_back(partial_match{c, len});
            }
        }
        std::stable_sort(all.begin(), all.end(),
            [](const partial_match& a, const partial_match& b) {
                return a.length > b.length;
            });
        return all;
    }

    //-----------------------------------------------------
    /** @brief match argument as a concatenation of consecutive, positional
     *         parameters in the order in which they were defined */
    template<bool flagFirst>
    bool match_sequence(const state& s, const candidates& reachable,
                        const arg_string& arg, const node_list&, tier t,
                        match_results& next)
    {
        const auto starts = prefix_matches(reachable, arg,
            [&](const candidate& c) {
                const auto& n = nodes_[c.node];
                return in_tier(c,t) && n.blocking &&
                       (is_flag(*n.param) || (!flagFirst && n.joinable));
            });

        for(const auto& m : starts) {
            const auto firstEvent = events_.size();
            const auto after = after_match(s, m.cand, arg.substr(0,m.length));
            search history;
            if(continue_sequence(after, m.cand.node, arg.substr(m.length),
                                 history, next.primary)) return true;
            forget_events(firstEvent);
        }
        return false;
    }

    //-----------------------------------------------------
    /** @brief one step of a search for a concatenation of parameters;
     *         an explicit stack is used instead of recursion, because the
     *         depth depends on the length of the argument */
    struct search_step {
        state from;
        arg_suffix rest;
        std::vector<partial_match> matches;
        std::size_t next = 0;        //index of next match to try
        std::size_t firstEvent = 0;  //first event of current match
        std::size_t numFound = 0;    //results before current match was tried

        search_step(state s, arg_suffix r, std::vector<partial_match> all) :
            from(std::move(s)), rest(r), matches(std::move(all))
        {}

        /** @brief gives up starting state, if it isn't needed anymore */
        state take_state() {
            if(next < matches.size()) return from;
            return std::move(from);
        }
    };

    //-----------------------------------------------------
    bool continue_sequence(state start, int first, const arg_string& arg,
                           search& history, states& next)
    {
        std::vector<search_step> steps;

        //returns true, if whole argument was matched
        const auto enter = [&](state s, arg_string::size_type begin) {
            if(begin >= arg.size()) {
                add_state(next, std::move(s), events_.size());
                return true;
            }
            const auto rest = arg.substr(begin);
            const auto suffix = arg_suffix{begin, false};
            const auto flags = nodes_.flags_matching(rest);
            auto more = prefix_matches(
                reachable_params(s, select(flags, true, clean)), rest,
                [&](const candidate& c) {
                    return !c.violation && c.restart < 0 && nodes_[c.node].blocking &&
                           nodes_[c.node].parent == nodes_[first].parent;
                });

            if(more.empty() || history.visited(s, suffix)) return false;
            history.remember(s, suffix, more.size());
            steps.emplace_back(std::move(s), suffix, std::move(more));
            return false;
        };

        if(enter(std::move(start), 0)) return true;

        while(!steps.empty()) {
            auto& step = steps.back();
            if(step.next > 0) forget_events(step.firstEvent);

            if(step.next >= step.matches.size() || !history.next_step()) {
                steps.pop_back();
                continue;
            }
            const auto m = step.matches[step.next];
            ++step.next;
            step.firstEvent = events_.size();
            const auto begin = step.rest.begin;
            if(enter(after_match(step.take_state(), m.cand, arg.substr(begin, m.length)),
                     begin + m.length)) return true;
        }
        return false;
    }

    //-----------------------------------------------------
    /** @brief splits of one argument from one starting state */
    struct join_results {
        explicit join_results(states& out, states* other = nullptr) noexcept :
            primary{out}, fallback{other}
        {}

        states& primary;
        states* fallback;  //nullptr: only accept the first complete split
        bool foundComplete = false;

        bool done() const noexcept {
            return is_full(primary) ||
                   (foundComplete && (!fallback || is_full(*fallback)));
        }

        std::size_t size() const noexcept {
            return primary.size() + (fallback ? fallback->size() : 0);
        }
    };

    /** @brief match argument as a concatenation of joinable parameters */
    template<bool flags>
    bool match_joined(const state& s, const candidates& reachable,
                      const arg_string& arg, const node_list& argFlags, tier t,
                      match_results& next)
    {
        auto* fallback = flags && t == clean ? &next.fallback : nullptr;
        join_results splits{next.primary, fallback};
        auto& steps = next.joinSteps[flags ? 1 : 0][t];
        for(auto g : nodes_.joinable_groups()) {
            if(std::none_of(reachable.begin(), reachable.end(),
                [&](const candidate& c) {
                    return nodes_.is_inside(c.node, g);
                })) continue;

            search history{steps};
            join(s, g, 0, flags, arg, argFlags,
                 flags ? join_prefix(g) : arg_string{}, t, history, splits);
            steps = history.steps_left();
            if(splits.done()) break;
        }
        //all other states together get less effort than the first one
        steps = (std::min)(steps, more_join_steps + 16 * arg.size());
        return splits.foundComplete;
    }

    //-----------------------------------------------------
    static bool same_flag_char(char a, char b, bool nocase) noexcept {
        return nocase ? str::ascii_lower(a) == str::ascii_lower(b) : a == b;
    }

    template<class Match>
    void match_flag_end(int node, const arg_string& flag, const arg_string& arg,
                        arg_string::size_type end, arg_string::size_type prefixLength,
                        Match match) const
    {
        const bool nocase = nodes_[node].param->nocase();
        for(auto i = flag.size(); i > 0 && end > 0; ) {
            if(!same_flag_char(flag[--i], arg[--end], nocase)) break;

            //after the first flag, join can restore an omitted prefix
            if(i == 0 || (i == prefixLength && end > 0)) {
                match(end);
            }
        }
    }

    //-----------------------------------------------------
    //bit zero records unconstrained reachability of a suffix
    using choice_mask = std::uint_least32_t;

    static choice_mask choice_bit(int index) noexcept {
        return choice_mask(1) << index;
    }

    /** @brief small groups use node offsets directly, large ones use a
     *         compact list of nodes relevant to this argument */
    struct split_table {
        static constexpr int bits = std::numeric_limits<choice_mask>::digits;
        const int group;
        const bool compact;
        int size;
        int ids[bits];
        std::vector<choice_mask> possible;

        split_table(int g, int end) :
            group{g}, compact{end-g > bits}, size{compact ? 1 : end-g}
        {
            if(compact) ids[0] = g;
        }

        int node(int i) const noexcept { return compact ? ids[i] : group+i; }

        int index(int id) const {
            if(!compact) return id-group;
            return int(std::find(ids, ids+size, id) - ids);
        }
    };

    /** @brief a joined flag may omit its common prefix, but the rest
     *         of the flag must occur in the argument */
    static bool flag_may_occur(const parameter& param, const arg_string& arg,
                               arg_string::size_type prefixLength, std::size_t& remaining)
    {
        const bool nocase = param.nocase();
        for(const auto& flag : param.flags()) {
            if(!remaining) return true;
            --remaining;
            if(flag.size() <= prefixLength) return true;
            const auto length = flag.size() - prefixLength;
            if(length > arg.size()) continue;
            for(std::size_t i = 0; i <= arg.size()-length; ++i) {
                std::size_t j = 0;
                for(; j < length; ++j) {
                    if(!remaining) return true;
                    --remaining;
                    if(!same_flag_char(flag[prefixLength+j], arg[i+j], nocase)) break;
                }
                if(j == length) return true;
            }
        }
        return false;
    }

    /** @brief retain matching parameters and their ancestors in large groups */
    bool collect_split_nodes(split_table& table, const arg_string& arg,
                             arg_string::size_type prefixLength, std::size_t remaining) const
    {
        const auto g = table.group;
        for(int i = g+1; i < nodes_[g].end; ++i) {
            if(!remaining) return false;
            --remaining;
            const auto param = nodes_[i].param;
            if(!param || !flag_may_occur(*param, arg, prefixLength, remaining)) continue;

            const auto first = table.size;
            for(int id = i; table.index(id) == table.size; id = nodes_[id].parent) {
                if(table.size == split_table::bits) return false;
                table.ids[table.size++] = id;
            }
            //keep the new path in the same order as the original tree
            std::reverse(table.ids+first, table.ids+table.size);
        }
        return true;
    }

    struct split_rule {
        choice_mask allowed = ~choice_mask(0);
        choice_mask choices = 0;
        std::size_t longest = 0;
    };
    using split_rules = split_rule[split_table::bits];

    /** @brief build the masks if the estimated work per suffix fits the limit */
    bool prepare_split_rules(const split_table& table, split_rules& rules,
                             std::size_t remaining) const
    {
        int parent[split_table::bits];
        if(std::size_t(table.size) > remaining) return false;
        remaining -= std::size_t(table.size);
        for(int i = 1; i < table.size; ++i) {
            const auto& n = nodes_[table.node(i)];
            parent[i] = table.index(n.parent);
            const auto& p = nodes_[n.parent];
            if(p.exclusive && !p.repeatable && !p.inRepeatGroup)
                rules[parent[i]].choices |= choice_bit(i);
            if(!n.param) continue;
            for(const auto& f : n.param->flags()) {
                if(f.size() >= remaining) return false;
                remaining -= f.size()+1;
            }
        }

        for(int i = 1; i < table.size; ++i) {
            const auto& n = nodes_[table.node(i)];
            if(!n.param) continue;
            auto& compatible = rules[i].allowed;
            //a bit tests either the selected alternative or whether the
            //suffix can omit a parameter whose repeat limit was reached
            if(!rules[parent[i]].choices && !n.inRepeatGroup && !n.param->repeat_unlimited())
                compatible &= ~choice_bit(i);
            for(int c = i; c != 0; c = parent[c]) {
                const auto siblings = rules[parent[c]].choices;
                compatible &= ~(siblings & ~choice_bit(c));
            }
        }
        return true;
    }

    /** @brief check whether each observed set of parameters can cover the
     *         bytes that only its members can match (Hall-type bound) */
    bool has_flag_capacity(const split_table& table, const split_rules& rules,
                           std::vector<choice_mask>& suppliers, std::size_t subsetChecks) const
    {
        std::sort(suppliers.begin(), suppliers.end());
        for(auto first = suppliers.begin(); first != suppliers.end(); ) {
            const auto mask = *first;
            const auto last = std::upper_bound(first, suppliers.end(), mask);
            const auto demand = std::size_t(last-first);
            //every proper subset has a smaller mask and precedes this run
            const auto earlier = std::size_t(first-suppliers.begin());
            const auto maxDemand = earlier + demand;
            std::size_t capacity = 0;
            for(int i = 1; i < table.size && capacity < maxDemand; ++i) {
                if(!(mask & choice_bit(i))) continue;
                const auto& n = nodes_[table.node(i)];
                const auto uses = n.inRepeatGroup ? maxDemand :
                    (std::min)(maxDemand, std::size_t(n.maxRepeat));
                capacity += rules[i].longest * uses;
            }
            if(capacity < demand) return false;
            if(capacity < maxDemand && earlier <= subsetChecks) {
                subsetChecks -= earlier;
                const auto subsetDemand = std::count_if(suppliers.begin(), first,
                    [mask](choice_mask m) { return (m & mask) == m; });
                if(capacity < demand + std::size_t(subsetDemand)) return false;
            }
            first = last;
        }
        return true;
    }

    /** @brief rule out impossible flag splits by checking suffixes from the end
     *  @return true if a split is still possible or the check exceeds its limits */
    bool check_flag_splits(split_table& table, const arg_string& arg,
                           arg_string::size_type prefixLength) const
    {
        constexpr std::size_t maxWork = 256 * 1024;
        constexpr std::size_t maxLength = 4096;
        if(arg.empty() || arg.size() > maxLength) return true;
        if(table.compact && !collect_split_nodes(table, arg, prefixLength, maxWork))
            return true;

        split_rules rules;
        if(!prepare_split_rules(table, rules, maxWork / arg.size())) return true;

        auto& possible = table.possible;
        std::vector<choice_mask> suppliers(arg.size());
        possible.resize(arg.size()+1);
        possible.back() = ~choice_mask(0);
        auto forcedEnd = arg.size();
        for(auto end = arg.size(); end > 0; --end) {
            if(!possible[end]) continue;
            auto begin = end;
            bool uniqueStart = true;
            for(int i = 1; i < table.size; ++i) {
                const auto id = table.node(i);
                const auto param = nodes_[id].param;
                if(!param) continue;

                const auto record_match = [&](std::size_t pos) {
                    //different splits of this suffix can satisfy different bits
                    possible[pos] |= possible[end] & rules[i].allowed;
                    if(begin != end && begin != pos) uniqueStart = false;
                    begin = pos;
                    auto& longest = rules[i].longest;
                    longest = (std::max)(longest, end-pos);
                    for(auto j = pos; j < end; ++j) suppliers[j] |= choice_bit(i);
                };
                for(const auto& flag : param->flags()) {
                    match_flag_end(id, flag, arg, end, prefixLength, record_match);
                }
            }
            if(end == forcedEnd && uniqueStart) forcedEnd = begin;
        }
        if(!possible.front()) return false;
        for(const auto& rule : rules) {
            if(rule.choices && !(rule.choices & possible.front())) return false;
        }

        if(!has_flag_capacity(table, rules, suppliers, maxWork)) return false;

        //a suffix with unique boundaries leaves a prefix every split must cover
        return forcedEnd == 0 || forcedEnd == arg.size() ||
               may_match_joined_flags(table.group, arg, prefixLength, forcedEnd);
    }

    /** @brief can this suffix respect the choices already made? */
    bool may_finish_split(const split_table& table, const state& s, std::size_t pos) const
    {
        const auto possible = table.possible[pos];
        if(!possible) return false;
        const auto blocked = [&](int id) {
            const auto i = table.index(id);
            return i < table.size && !(possible & choice_bit(i));
        };
        for(const auto& a : s.nodes) {
            if(!a.hit || !nodes_.is_inside(a.node, table.group)) continue;
            const auto& n = nodes_[a.node];
            if(n.inRepeatGroup) continue;
            if(n.param) {
                if(!nodes_[n.parent].exclusive && is_exhausted(a, a.node) &&
                   blocked(a.node)) return false;
            }
            else if(n.exclusive && !n.repeatable && a.pos >= 0) {
                const auto selected = n.children[std::size_t(a.pos)];
                if(blocked(selected)) return false;
            }
        }
        return true;
    }

    //-----------------------------------------------------
    /** @brief match flags from the end, ignoring order, prior matches
     *         and conflicts
     * @return true if a split is found or the search limit is reached */
    bool may_match_joined_flags(int g, const arg_string& arg,
                                arg_string::size_type prefixLength,
                                arg_string::size_type end) const
    {
        std::size_t remaining = max_suffix_checks;  //nodes and flag characters
        const auto size = std::size_t(nodes_[g].end - g);
        if(size > remaining) return true;

        struct suffix {
            arg_string::size_type end;
            int node;
            bool backtrack;  //undo this match when revisited
        };
        std::vector<suffix> pending{{end, g, false}};

        std::vector<int> used(size, 0);
        while(!pending.empty()) {
            const auto s = pending.back();
            if(s.end == 0) return true;

            //all flags of a parameter share its repeat count
            auto& count = used[std::size_t(s.node - g)];
            if(s.backtrack) {
                --count;
                pending.pop_back();
                continue;
            }
            ++count;
            pending.back().backtrack = true;

            if(size > remaining) return true;
            remaining -= size;
            for(int i = g+1; i < nodes_[g].end; ++i) {
                const auto& n = nodes_[i];
                if(!n.param) continue;
                //a new group cycle can reset the count
                if(!n.inRepeatGroup && used[std::size_t(i-g)] >= n.maxRepeat) continue;

                for(const auto& flag : n.param->flags()) {
                    if(flag.size() > remaining) return true;
                    remaining -= flag.size();
                    match_flag_end(i, flag, arg, s.end, prefixLength,
                        [&](std::size_t pos) { pending.push_back({pos, i, false}); });
                }
            }
        }
        return false;
    }

    //-----------------------------------------------------
    /**
     * @param root    restricts reachable parameters
     * @param argFlags  parameters with flags that match beginning of argument
     * @param prefix  will be prepended to the remaining argument
     *                so that "-a" and "-b" can be found in "-ab"
     */
    void join(const state& start, int g, int root, bool flags,
              const arg_string& arg, const node_list& argFlags,
              const arg_string& prefix, tier t,
              search& history, join_results& splits)
    {
        std::vector<search_step> steps;
        split_table table{g, nodes_[g].end};
        const auto initialSteps = history.steps_left();
        const auto initialResults = splits.size();
        const auto initialEvents = events_.size();
        //only clean flag searches collect alternative splits
        bool checkSuffix = splits.fallback != nullptr;

        const auto enter = [&](state s, const arg_suffix& suffix,
                               const arg_string& rest, const node_list& restFlags)
        {
            if(history.visited(s, suffix)) return;

            auto sel = select(restFlags, !flags, t);
            sel.first = g;
            sel.last = nodes_[g].end;

            auto matches = prefix_matches(
                reachable_params(s, sel, root), rest,
                [&](const candidate& c) {
                    return nodes_.is_inside(c.node, g) && c.violation <= t &&
                           (!flags || is_flag(*nodes_[c.node].param));
                });

            if(matches.empty()) return;
            history.remember(s, suffix, matches.size());
            steps.emplace_back(std::move(s), suffix, std::move(matches));
        };

        enter(start, arg_suffix{0, false}, arg, argFlags);

        while(!steps.empty()) {
            auto& step = steps.back();
            if(step.next > 0) {
                //saved splits still refer to the events of previous matches
                if(splits.size() == step.numFound) forget_events(step.firstEvent);
                if(splits.done()) {
                    steps.pop_back();
                    continue;
                }
                //save steps for alternative splits and other groups
                if(checkSuffix && step.next < step.matches.size() &&
                   initialSteps - history.steps_left() >= min_steps_before_suffix_check) {
                    checkSuffix = false;
                    if(splits.size() == initialResults &&
                       (!may_match_joined_flags(g, arg, prefix.size(), arg.size()) ||
                        !check_flag_splits(table, arg, prefix.size()))) {
                        forget_events(initialEvents);
                        return;
                    }
                }
            }
            //start pruning branches when a single split could use all
            //remaining steps (at most one step per byte of the argument)
            if(!table.possible.empty() && history.steps_left() <= arg.size() &&
               step.next < step.matches.size() && splits.size() == initialResults &&
               !may_finish_split(table, step.from, step.rest.begin)) {
                steps.pop_back();
                continue;
            }
            if(step.next >= step.matches.size() || !history.next_step()) {
                steps.pop_back();
                continue;
            }

            const auto m = step.matches[step.next];
            ++step.next;
            const auto firstEvent = events_.size();
            step.firstEvent = firstEvent;
            step.numFound = splits.size();
            //all flags are longer than their common prefix
            const auto current = step.rest;
            const auto length = m.length - (current.prefixed ? prefix.size() : 0);
            auto piece = arg.substr(current.begin, length);
            if(current.prefixed) piece.insert(0, prefix);
            auto after = after_match(step.take_state(), m.cand, piece);
            arg_suffix suffix{current.begin + length, false};

            if(suffix.begin >= arg.size()) {
                //later arguments can complete a group or rule out a split
                if(!splits.foundComplete && !is_incomplete(after, g)) {
                    splits.foundComplete = true;
                    add_state(splits.primary, std::move(after), firstEvent);
                }
                else if(splits.fallback) {
                    add_state(*splits.fallback, std::move(after), firstEvent);
                }
                continue;
            }

            auto rest = arg.substr(suffix.begin);
            const bool nocase = nodes_[m.cand.node].param->nocase();
            if(!prefix.empty() && !(nocase ? str::has_prefix_nocase(rest, prefix)
                                           : str::has_prefix(rest, prefix))) {
                rest.insert(0, prefix);
                suffix.prefixed = true;
            }
            enter(std::move(after), suffix, rest, nodes_.flags_matching(rest));
        }
    }

    //-----------------------------------------------------
    /** @brief common prefix of all flags that doesn't contain a whole flag */
    const arg_string& join_prefix(int g)
    {
        const auto& groups = nodes_.joinable_groups();
        if(joinPrefixes_.empty()) {
            joinPrefixes_.reserve(groups.size());
            for(auto i : groups) joinPrefixes_.push_back(make_join_prefix(i));
        }
        return joinPrefixes_[std::size_t(
            std::lower_bound(groups.begin(), groups.end(), g) - groups.begin())];
    }

    arg_string make_join_prefix(int g) const
    {
        const auto flags = nodes_[g].grp->all_flags();
        if(flags.empty()) return arg_string{};
        auto prefix = str::longest_common_prefix(flags);
        if(std::find(flags.begin(), flags.end(), prefix) != flags.end()) {
            const auto last = std::find_if(prefix.begin(), prefix.end(),
                [](char c) {
                    return std::isalnum(static_cast<unsigned char>(c));
                });
            //flag without any special prefix characters
            if(last == prefix.end()) return arg_string{};
            prefix.erase(last, prefix.end());
        }
        return prefix;
    }


    //---------------------------------------------------------------
    // matching of unreachable parameters
    //---------------------------------------------------------------
    struct arg_piece {
        int node;
        arg_string arg;
    };
    using arg_pieces = std::vector<arg_piece>;

    /** @brief argument as concatenation of joinable parameters;
     *         doesn't depend on previous arguments */
    struct blocked_joined {
        arg_pieces flags;
        arg_pieces any;
        bool flagsKnown = false;
        bool anyKnown = false;
    };

    //-----------------------------------------------------
    bool try_match_blocked(state& s, const arg_string& arg,
                           const node_list& argFlags, blocked_joined& joined)
    {
        const auto pieces = find_blocked(s, arg, argFlags, joined);

        for(const auto& p : pieces) {
            event e;
            e.node = p.node;
            e.index = index_;
            e.arg = p.arg;
            find_conflicts(s, p.node, e);
            e.blocked = !e.conflict;
            record(s, std::move(e));
            ++s.errors;
        }
        return !pieces.empty();
    }

    //-----------------------------------------------------
    arg_pieces find_blocked(const state& s, const arg_string& arg,
                            const node_list& argFlags, blocked_joined& joined)
    {
        for(bool flags : {true, false}) {
            const auto params = in_blocked_order(s,
                flags ? argFlags : nodes_.values());

            for(auto n : params) {
                if(matches_fully(*nodes_[n].param, arg)) {
                    return arg_pieces{arg_piece{n, arg}};
                }
            }
            if(flags) {
                if(!joined.flagsKnown) {
                    joined.flags = find_blocked_joined(arg, argFlags, true);
                    joined.flagsKnown = true;
                }
                if(!joined.flags.empty()) return joined.flags;
            }
            //sequences that start with a flag were already tried
            for(auto n : params) {
                if(nodes_[n].blocking) {
                    arg_pieces pieces;
                    if(find_blocked_sequence(n, arg, pieces)) return pieces;
                }
            }
        }

        if(!joined.anyKnown) {
            joined.any = find_blocked_joined(arg, argFlags, false);
            joined.anyKnown = true;
        }
        return joined.any;
    }

    //-----------------------------------------------------
    /** @brief parameters after the last match come first */
    node_list in_blocked_order(const state& s, const node_list& params) const
    {
        node_list ordered;
        ordered.reserve(params.size());
        for(int catchAll = 0; catchAll < 2; ++catchAll) {
            for(int before = 0; before < 2; ++before) {
                for(auto n : params) {
                    if(nodes_[n].catchAll == bool(catchAll) &&
                       (n < s.lastMatch ||
                        (n == s.lastMatch && !nodes_[n].repeatable &&
                         nodes_[n].inRepeatGroup)) == bool(before)) ordered.push_back(n);
                }
            }
        }
        return ordered;
    }

    //-----------------------------------------------------
    bool find_blocked_sequence(int first, const arg_string& arg,
                               arg_pieces& pieces) const
    {
        const auto& start = nodes_[first];
        if(!start.param || !start.blocking) return false;
        const auto& siblings = nodes_[start.parent].children;
        const auto offset = std::size_t(start.position);
        const auto count = siblings.size() - offset;

        //explicit stack, because the depth depends on the argument's length
        struct piece {
            std::size_t sibling;           //relative to first parameter
            arg_string::size_type begin;
            arg_string::size_type length;
            int tried;                     //number of tried continuations
        };
        std::vector<piece> found;
        std::vector<bool> visited;  //each combination is only tried once

        const auto enter = [&](std::size_t sibling, arg_string::size_type begin) {
            if(sibling >= count) return;
            const auto& node = nodes_[siblings[offset + sibling]];
            if(!node.param || !node.blocking) return;
            if(begin > 0) {
                if(visited.empty()) visited.resize(count * arg.size(), false);
                const auto i = sibling * arg.size() + begin;
                if(visited[i]) return;
                visited[i] = true;
            }
            const auto len = prefix_match_length(*node.param, arg.substr(begin));
            if(len > 0) found.push_back(piece{sibling, begin, len, 0});
        };

        enter(0, 0);

        while(!found.empty()) {
            auto& last = found.back();
            const auto end = last.begin + last.length;
            if(end >= arg.size()) {
                for(const auto& p : found) {
                    pieces.push_back(arg_piece{siblings[offset + p.sibling],
                                               arg.substr(p.begin, p.length)});
                }
                return true;
            }
            const auto sibling = last.sibling;
            switch(last.tried++) {
                case 0:
                    if(nodes_[siblings[offset + sibling]].repeatable) enter(sibling, end);
                    break;
                case 1:
                    enter(sibling + 1, end);
                    break;
                default:
                    found.pop_back();
                    break;
            }
        }
        return false;
    }

    //-----------------------------------------------------
    arg_pieces find_blocked_joined(const arg_string& arg,
                                   const node_list& argFlags, bool flags)
    {
        arg_pieces pieces;
        if(flags && argFlags.empty()) return pieces;

        const auto oldSize = events_.size();
        for(auto g : nodes_.joinable_groups()) {
            search history;
            states found;
            join_results splits{found};
            join(state{}, g, g, flags, arg, argFlags,
                 flags ? join_prefix(g) : arg_string{}, clean, history, splits);
            if(!found.empty()) {
                for(auto i : event_chain(found.front())) {
                    pieces.push_back(arg_piece{events_[i].node, events_[i].arg});
                }
            }
            forget_events(oldSize);
            if(!pieces.empty()) break;
        }
        return pieces;
    }


    //---------------------------------------------------------------
    // results
    //---------------------------------------------------------------
    /** @brief first interpretation without any error or
     *         the first one with the smallest number of errors */
    const state& best_state() const
    {
        const auto ok = std::find_if(states_.begin(), states_.end(),
            [this](const state& s) {
                return s.errors < 1 && !is_incomplete(s, 0);
            });
        if(ok != states_.end()) return *ok;

        return *std::min_element(states_.begin(), states_.end(),
            [](const state& a, const state& b) { return a.errors < b.errors; });
    }

    //-----------------------------------------------------
    /** @brief indices of all events that lead to a state, oldest first */
    std::vector<std::size_t> event_chain(const state& s) const
    {
        std::vector<std::size_t> chain;
        for(int i = s.lastEvent; i >= 0; i = events_[std::size_t(i)].previous) {
            chain.push_back(std::size_t(i));
        }
        std::reverse(chain.begin(), chain.end());
        return chain;
    }

    //-----------------------------------------------------
    arg_mappings make_mappings(const state& s) const
    {
        const auto chain = event_chain(s);
        std::vector<std::size_t> occurrences(std::size_t(nodes_.size()), 0);
        std::vector<int> conflicts;
        for(auto i : chain) {
            const auto& with = events_[i].conflictsWith;
            conflicts.insert(conflicts.end(), with.begin(), with.end());
        }
        std::sort(conflicts.begin(), conflicts.end());

        arg_mappings args;
        args.reserve(chain.size());
        for(auto i : chain) {
            const auto& e = events_[i];
            if(e.missing) continue;
            arg_mapping m{e.index, e.arg};
            if(e.node >= 0) {
                m.param_ = nodes_[e.node].param;
                m.inRepeatGroup_ = nodes_[e.node].inRepeatGroup;
                auto& occurred = occurrences[std::size_t(e.node)];
                m.repeat_ = occurred;
                if(!e.blocked) ++occurred;
                m.blocked_ = e.blocked;
                m.conflict_ = e.conflict ||
                    std::binary_search(conflicts.begin(), conflicts.end(), int(i));
            }
            args.push_back(std::move(m));
        }
        return args;
    }


    //---------------------------------------------------------------
    detail::cli_nodes nodes_;
    std::vector<event> events_;
    std::vector<state> states_;
    std::size_t numPreferred_;  //leading states matched together
    arg_index index_;
    arg_index firstIndex_;
    arg_index eaten_;
    std::vector<arg_string> joinPrefixes_;  //one for each joinable group
    mutable arg_mappings args_;
    mutable bool argsValid_;
};




/*************************************************************************//**
 *
 * @brief contains argument -> parameter mappings
 *        and missing parameters
 *
 *****************************************************************************/
class parsing_result
{
public:
    using arg_mapping    = parser::arg_mapping;
    using arg_mappings   = parser::arg_mappings;
    using missing_event  = parser::missing_event;
    using missing_events = parser::missing_events;
    using iterator       = arg_mappings::const_iterator;

    //-----------------------------------------------------
    /** @brief default: empty result */
    parsing_result() = default;

    parsing_result(arg_mappings arg2param, missing_events misses):
        arg2param_{std::move(arg2param)}, missing_{std::move(misses)}
    {}

    //-----------------------------------------------------
    /** @brief returns number of arguments that could not be mapped to
     *         a parameter
     */
    arg_mappings::size_type
    unmapped_args_count() const noexcept {
        return static_cast<arg_mappings::size_type>(
            std::count_if(arg2param_.begin(), arg2param_.end(),
                [](const arg_mapping& a){ return !a.param(); }));
    }

    /** @brief returns if any argument could only be matched by an
     *         unreachable parameter
     */
    bool any_blocked() const noexcept {
        return std::any_of(arg2param_.begin(), arg2param_.end(),
            [](const arg_mapping& a){ return a.blocked(); });
    }

    /** @brief returns if any argument matched more than one parameter
     *         that were mutually exclusive */
    bool any_conflict() const noexcept {
        return std::any_of(arg2param_.begin(), arg2param_.end(),
            [](const arg_mapping& a){ return a.conflict(); });
    }

    /** @brief returns if any parameter matched repeatedly although
     *         it was not allowed to */
    bool any_bad_repeat() const noexcept {
        return std::any_of(arg2param_.begin(), arg2param_.end(),
            [](const arg_mapping& a){ return a.bad_repeat(); });
    }

    /** @brief returns true if any parsing error / violation of the
     *         command line interface definition occurred */
    bool any_error() const noexcept {
        return unmapped_args_count() > 0 || !missing().empty() ||
               any_blocked() || any_conflict() || any_bad_repeat();
    }

    /** @brief returns true if no parsing error / violation of the
     *         command line interface definition occurred */
    explicit operator bool() const noexcept { return !any_error(); }

    /** @brief access to range of missing parameter match events */
    const missing_events& missing() const noexcept { return missing_; }

    /** @brief returns non-mutating iterator to position of
     *         first argument -> parameter mapping  */
    iterator begin() const noexcept { return arg2param_.begin(); }
    /** @brief returns non-mutating iterator to position one past the
     *         last argument -> parameter mapping  */
    iterator end()   const noexcept { return arg2param_.end(); }

private:
    //-----------------------------------------------------
    arg_mappings arg2param_;
    missing_events missing_;
};




namespace detail {

/*************************************************************************//**
 *
 * @brief correct some common problems
 *        does not - and MUST NOT - change the number of arguments
 *        (no insertions or deletions allowed)
 *
 *****************************************************************************/
inline void
sanitize_args(arg_list& args, const group& cli)
{
    //e.g. {"-o12", ".34"} -> {"-o", "12.34"} if "-o" is a flag

    if(args.empty()) return;

    const auto is_flag = [&cli](const arg_string& arg) {
        bool found = false;
        for_all_params(cli, [&](const parameter& p) {
            found = found || (!p.flags().empty() && !arg.empty() &&
                              p.match(arg).length() == arg.size());
        });
        return found;
    };

    for(auto i = begin(args)+1; i != end(args); ++i) {
        if(i->size() > 1 &&
            i->front() == '.' &&
            std::isdigit(static_cast<unsigned char>((*i)[1])) )
        {
            //find trailing digits in previous arg
            using std::prev;
            auto& prv = *prev(i);
            auto fstDigit = std::find_if_not(prv.rbegin(), prv.rend(),
                [](arg_string::value_type c){
                    return std::isdigit(static_cast<unsigned char>(c));
                }).base();

            //handle leading sign
            if(fstDigit > prv.begin() &&
                (*prev(fstDigit) == '+' || *prev(fstDigit) == '-'))
            {
                --fstDigit;
            }

            if(fstDigit == prv.end()) continue;

            //digits must directly follow a flag
            if(!is_flag(arg_string(prv.begin(), fstDigit))) continue;

            //prepend digits from previous arg
            i->insert(begin(*i), fstDigit, end(prv));

            //erase digits in previous arg
            prv.erase(fstDigit, end(prv));
        }
    }
}



/*************************************************************************//**
 *
 * @brief executes actions based on a parsing result
 *
 *****************************************************************************/
inline void
execute_actions(const parsing_result& res)
{
    for(const auto& m : res) {
        if(m.param()) {
            const auto& param = *(m.param());

            if(m.repeat() > 0) param.notify_repeated(m.index());
            if(m.blocked())    param.notify_blocked(m.index());
            if(m.conflict())   param.notify_conflict(m.index());
            //main action
            if(!m.any_error()) param.execute_actions(m.arg());
        }
    }

    for(auto m : res.missing()) {
        if(m.param()) m.param()->notify_missing(m.after_index());
    }
}



/*************************************************************************//**
 *
 * @brief parses input args
 *
 *****************************************************************************/
inline parsing_result
parse_args(const arg_list& args, const group& cli,
           arg_index offset = 0)
{
    //parse args and store unrecognized arg indices
    parser parse{cli, offset};
    for(const auto& arg : args) {
        parse(arg);
    }

    return parsing_result{parse.args(), parse.missed()};
}

/*************************************************************************//**
 *
 * @brief parses input args & executes actions
 *
 *****************************************************************************/
inline parsing_result
parse_and_execute(const arg_list& args, const group& cli,
                  arg_index offset = 0)
{
    auto result = parse_args(args, cli, offset);

    execute_actions(result);

    return result;
}

} // namespace detail




/*************************************************************************//**
 *
 * @brief parses vector of arg strings and executes actions
 *
 *****************************************************************************/
inline parsing_result
parse(arg_list args, const group& cli)
{
    detail::sanitize_args(args, cli);
    return detail::parse_and_execute(args, cli);
}


/*************************************************************************//**
 *
 * @brief parses initializer_list of C-style arg strings and executes actions
 *
 *****************************************************************************/
inline parsing_result
parse(std::initializer_list<const char*> arglist, const group& cli)
{
    arg_list args;
    args.reserve(arglist.size());
    for(auto a : arglist) {
        args.push_back(a);
    }

    return parse(std::move(args), cli);
}


/*************************************************************************//**
 *
 * @brief parses range of arg strings and executes actions
 *
 *****************************************************************************/
template<class InputIterator>
inline parsing_result
parse(InputIterator first, InputIterator last, const group& cli)
{
    return parse(arg_list(first,last), cli);
}


/*************************************************************************//**
 *
 * @brief parses the standard array of command line arguments; omits argv[0]
 *
 *****************************************************************************/
inline parsing_result
parse(const int argc, const char* const argv[], const group& cli,
      arg_index offset = 1)
{
    arg_list args;
    if(offset < argc) args.assign(argv+offset, argv+argc);
    detail::sanitize_args(args, cli);
    return detail::parse_and_execute(args, cli, offset);
}

//-------------------------------------------------------------------
inline parsing_result
parse(const int argc, char* argv[], const group& cli, arg_index offset = 1)
{
    return parse(argc, static_cast<const char* const*>(argv), cli, offset);
}






/*************************************************************************//**
 *
 * @brief filter predicate for parameters and groups;
 *        Can be used to limit documentation generation to parameter subsets.
 *
 *****************************************************************************/
class param_filter
{
public:
    /** @brief only allow parameters with given prefix */
    param_filter& prefix(const arg_string& p) noexcept {
        prefix_ = p; return *this;
    }
    /** @brief only allow parameters with given prefix */
    param_filter& prefix(arg_string&& p) noexcept {
        prefix_ = std::move(p); return *this;
    }
    const arg_string& prefix()  const noexcept { return prefix_; }

    /** @brief only allow parameters with given requirement status */
    param_filter& required(tri t)  noexcept { required_ = t; return *this; }
    tri           required() const noexcept { return required_; }

    /** @brief only allow parameters with given blocking status */
    param_filter& blocking(tri t)  noexcept { blocking_ = t; return *this; }
    tri           blocking() const noexcept { return blocking_; }

    /** @brief only allow parameters with given repeatable status */
    param_filter& repeatable(tri t)  noexcept { repeatable_ = t; return *this; }
    tri           repeatable() const noexcept { return repeatable_; }

    /** @brief only allow parameters with given docstring status */
    param_filter& has_doc(tri t)  noexcept { hasDoc_ = t; return *this; }
    tri           has_doc() const noexcept { return hasDoc_; }


    /** @brief returns true, if parameter satisfies all filters */
    bool operator() (const parameter& p) const noexcept {
        if(!prefix_.empty()) {
            if(!std::any_of(p.flags().begin(), p.flags().end(),
                [&](const arg_string& flag){
                    return str::has_prefix(flag, prefix_);
                })) return false;
        }
        if(required()   != p.required())     return false;
        if(blocking()   != p.blocking())     return false;
        if(repeatable() != p.repeatable())   return false;
        if(has_doc()    != !p.doc().empty()) return false;
        return true;
    }

private:
    arg_string prefix_;
    tri required_   = tri::either;
    tri blocking_   = tri::either;
    tri repeatable_ = tri::either;
    tri hasDoc_     = tri::yes;
};






/*************************************************************************//**
 *
 * @brief documentation formatting options
 *
 *****************************************************************************/
class doc_formatting
{
public:
    using string = doc_string;

    /** @brief same as 'first_column' */
#if __cplusplus >= 201402L
    [[deprecated]]
#endif
    doc_formatting& start_column(int col) { return first_column(col); }
#if __cplusplus >= 201402L
    [[deprecated]]
#endif
    int start_column() const noexcept { return first_column(); }

    /** @brief determines column where documentation printing starts */
    doc_formatting&
    first_column(int col) {
        //limit to [0,last_column] but push doc_column to the right if necessary
        if(col < 0) col = 0;
        else if(col > last_column()) col = last_column();
        firstCol_ = col;
        if(col > doc_column()) doc_column(col);
        return *this;
    }
    int first_column() const noexcept {
        return firstCol_;
    }

    /** @brief determines column where docstrings start */
    doc_formatting&
    doc_column(int col) {
        //limit to [first_column,last_column]
        if(col < 0) col = 0;
        else if(col < first_column()) col = first_column();
        else if(col > last_column()) col = last_column();
        docCol_ = col;
        return *this;
    }
    int doc_column() const noexcept {
        return docCol_;
    }

    /** @brief determines column that no documentation text must exceed;
     *         (text should be wrapped appropriately after this column)
     */
    doc_formatting&
    last_column(int col) {
        //limit to [first_column,oo] but push doc_column to the left if necessary
        if(col < first_column()) col = first_column();
        if(col < doc_column()) doc_column(col);
        lastCol_ = col;
        return *this;
    }

    int last_column() const noexcept {
        return lastCol_;
    }

    /** @brief determines indent of documentation lines
     *         for children of a documented group */
    doc_formatting& indent_size(int indent) { indentSize_ = indent; return *this; }
    int             indent_size() const noexcept  { return indentSize_; }

    /** @brief determines string to be used
     *         if a parameter has no flags and no label  */
    doc_formatting& empty_label(const string& label) {
        emptyLabel_ = label;
        return *this;
    }
    const string& empty_label() const noexcept { return emptyLabel_; }

    /** @brief determines string for separating parameters */
    doc_formatting& param_separator(const string& sep) {
        paramSep_ = sep;
        return *this;
    }
    const string& param_separator() const noexcept { return paramSep_; }

    /** @brief determines string for separating groups (in usage lines) */
    doc_formatting& group_separator(const string& sep) {
        groupSep_ = sep;
        return *this;
    }
    const string& group_separator() const noexcept { return groupSep_; }

    /** @brief determines string for separating alternative parameters */
    doc_formatting& alternative_param_separator(const string& sep) {
        altParamSep_ = sep;
        return *this;
    }
    const string& alternative_param_separator() const noexcept { return altParamSep_; }

    /** @brief determines string for separating alternative groups */
    doc_formatting& alternative_group_separator(const string& sep) {
        altGroupSep_ = sep;
        return *this;
    }
    const string& alternative_group_separator() const noexcept { return altGroupSep_; }

    /** @brief determines string for separating flags of the same parameter */
    doc_formatting& flag_separator(const string& sep) {
        flagSep_ = sep;
        return *this;
    }
    const string& flag_separator() const noexcept { return flagSep_; }

    /** @brief determines strings surrounding parameter labels */
    doc_formatting&
    surround_labels(const string& prefix, const string& postfix) {
        labelPre_ = prefix;
        labelPst_ = postfix;
        return *this;
    }
    const string& label_prefix()  const noexcept { return labelPre_; }
    const string& label_postfix() const noexcept { return labelPst_; }

    /** @brief determines strings surrounding optional parameters/groups */
    doc_formatting&
    surround_optional(const string& prefix, const string& postfix) {
        optionPre_ = prefix;
        optionPst_ = postfix;
        return *this;
    }
    const string& optional_prefix()  const noexcept { return optionPre_; }
    const string& optional_postfix() const noexcept { return optionPst_; }

    /** @brief determines strings surrounding repeatable parameters/groups */
    doc_formatting&
    surround_repeat(const string& prefix, const string& postfix) {
        repeatPre_ = prefix;
        repeatPst_ = postfix;
        return *this;
    }
    const string& repeat_prefix()  const noexcept { return repeatPre_; }
    const string& repeat_postfix() const noexcept { return repeatPst_; }

    /** @brief determines strings surrounding exclusive groups */
    doc_formatting&
    surround_alternatives(const string& prefix, const string& postfix) {
        alternPre_ = prefix;
        alternPst_ = postfix;
        return *this;
    }
    const string& alternatives_prefix()  const noexcept { return alternPre_; }
    const string& alternatives_postfix() const noexcept { return alternPst_; }

    /** @brief determines strings surrounding alternative flags */
    doc_formatting&
    surround_alternative_flags(const string& prefix, const string& postfix) {
        alternFlagPre_ = prefix;
        alternFlagPst_ = postfix;
        return *this;
    }
    const string& alternative_flags_prefix()  const noexcept { return alternFlagPre_; }
    const string& alternative_flags_postfix() const noexcept { return alternFlagPst_; }

    /** @brief determines strings surrounding non-exclusive groups */
    doc_formatting&
    surround_group(const string& prefix, const string& postfix) {
        groupPre_ = prefix;
        groupPst_ = postfix;
        return *this;
    }
    const string& group_prefix()  const noexcept { return groupPre_; }
    const string& group_postfix() const noexcept { return groupPst_; }

    /** @brief determines strings surrounding joinable groups */
    doc_formatting&
    surround_joinable(const string& prefix, const string& postfix) {
        joinablePre_ = prefix;
        joinablePst_ = postfix;
        return *this;
    }
    const string& joinable_prefix()  const noexcept { return joinablePre_; }
    const string& joinable_postfix() const noexcept { return joinablePst_; }

    /** @brief determines maximum number of flags per parameter to be printed
     *         in detailed parameter documentation lines */
    doc_formatting& max_flags_per_param_in_doc(int max) {
        maxAltInDocs_ = max > 0 ? max : 0;
        return *this;
    }
    int max_flags_per_param_in_doc() const noexcept { return maxAltInDocs_; }

    /** @brief determines maximum number of flags per parameter to be printed
     *         in usage lines */
    doc_formatting& max_flags_per_param_in_usage(int max) {
        maxAltInUsage_ = max > 0 ? max : 0;
        return *this;
    }
    int max_flags_per_param_in_usage() const noexcept { return maxAltInUsage_; }

    /** @brief determines number of empty rows after one single-line
     *         documentation entry */
    doc_formatting& line_spacing(int lines) {
        lineSpc_ = lines > 0 ? lines : 0;
        return *this;
    }
    int line_spacing() const noexcept { return lineSpc_; }

    /** @brief determines number of empty rows before and after a paragraph;
     *         a paragraph is defined by a documented group or if
     *         a parameter documentation entry used more than one line */
    doc_formatting& paragraph_spacing(int lines) {
        paragraphSpc_ = lines > 0 ? lines : 0;
        return *this;
    }
    int paragraph_spacing() const noexcept { return paragraphSpc_; }

    /** @brief determines if alternative flags with a common prefix should
     *         be printed in a merged fashion */
    doc_formatting& merge_alternative_flags_with_common_prefix(bool yes = true) {
        mergeAltCommonPfx_ = yes;
        return *this;
    }
    bool merge_alternative_flags_with_common_prefix() const noexcept {
        return mergeAltCommonPfx_;
    }

    /** @brief determines if joinable flags with a common prefix should
     *         be printed in a merged fashion */
    doc_formatting& merge_joinable_with_common_prefix(bool yes = true) {
        mergeJoinableCommonPfx_ = yes;
        return *this;
    }
    bool merge_joinable_with_common_prefix() const noexcept {
        return mergeJoinableCommonPfx_;
    }

    /** @brief determines if children of exclusive groups should be printed
     *         on individual lines if the exceed 'alternatives_min_split_size'
     */
    doc_formatting& split_alternatives(bool yes = true) {
        splitTopAlt_ = yes;
        return *this;
    }
    bool split_alternatives() const noexcept {
        return splitTopAlt_;
    }

    /** @brief determines how many children exclusive groups can have before
     *         their children are printed on individual usage lines */
    doc_formatting& alternatives_min_split_size(int size) {
        groupSplitSize_ = size > 0 ? size : 0;
        return *this;
    }
    int alternatives_min_split_size() const noexcept { return groupSplitSize_; }

    /** @brief determines if optional parameters and groups should be
     *         left out of usage lines */
    doc_formatting& hide_optional_in_usage(bool yes = true) {
        hideOptional_ = yes;
        return *this;
    }
    bool hide_optional_in_usage() const noexcept { return hideOptional_; }

    /** @brief determines if parameter documentation entries with the same
     *         flags/label and the same docstring should be printed only once */
    doc_formatting& hide_duplicates_in_doc(bool yes = true) {
        hideDuplicates_ = yes;
        return *this;
    }
    bool hide_duplicates_in_doc() const noexcept { return hideDuplicates_; }

    /** @brief determines whether to ignore new line characters in docstrings
     */
    doc_formatting& ignore_newline_chars(bool yes = true) {
        ignoreNewlines_ = yes;
        return *this;
    }
    bool ignore_newline_chars() const noexcept {
        return ignoreNewlines_;
    }

private:
    string paramSep_      = string(" ");
    string groupSep_      = string(" ");
    string altParamSep_   = string("|");
    string altGroupSep_   = string(" | ");
    string flagSep_       = string(", ");
    string labelPre_      = string("<");
    string labelPst_      = string(">");
    string optionPre_     = string("[");
    string optionPst_     = string("]");
    string repeatPre_     = string("");
    string repeatPst_     = string("...");
    string groupPre_      = string("(");
    string groupPst_      = string(")");
    string alternPre_     = string("(");
    string alternPst_     = string(")");
    string alternFlagPre_ = string("");
    string alternFlagPst_ = string("");
    string joinablePre_   = string("(");
    string joinablePst_   = string(")");
    string emptyLabel_    = string("");
    int firstCol_ = 8;
    int docCol_ = 20;
    int lastCol_ = 100;
    int indentSize_ = 4;
    int maxAltInUsage_ = 1;
    int maxAltInDocs_ = 32;
    int lineSpc_ = 0;
    int paragraphSpc_ = 1;
    int groupSplitSize_ = 3;
    bool splitTopAlt_ = true;
    bool mergeAltCommonPfx_ = false;
    bool mergeJoinableCommonPfx_ = true;
    bool hideOptional_ = false;
    bool hideDuplicates_ = false;
    bool ignoreNewlines_ = false;
};



namespace detail {

/*************************************************************************//**
 *
 * @brief stream decorator
 *        that applies formatting like line wrapping
 *
 *****************************************************************************/
template<class OStream = std::ostream, class StringT = doc_string>
class formatting_ostream
{
public:
    using string_type = StringT;
    using size_type   = typename string_type::size_type;
    using char_type   = typename string_type::value_type;

    formatting_ostream(OStream& os):
        os_(os),
        curCol_{0}, firstCol_{0}, lastCol_{100},
        hangingIndent_{0}, paragraphSpacing_{0}, paragraphSpacingThreshold_{2},
        curBlankLines_{0}, curParagraphLines_{1},
        totalNonBlankLines_{0},
        ignoreInputNls_{false}
    {}


    //---------------------------------------------------------------
    const OStream& base() const noexcept { return os_; }
          OStream& base()       noexcept { return os_; }

    bool good() const { return os_.good(); }


    //---------------------------------------------------------------
    /** @brief determines the leftmost border of the text body */
    formatting_ostream& first_column(int c) {
        firstCol_ = c < 0 ? 0 : c;
        return *this;
    }
    int first_column() const noexcept { return firstCol_; }

    /** @brief determines the rightmost border of the text body */
    formatting_ostream& last_column(int c) {
        lastCol_ = c < 0 ? 0 : c;
        return *this;
    }

    int last_column() const noexcept { return lastCol_; }

    int text_width() const noexcept {
        return lastCol_ - firstCol_;
    }

    /** @brief additional indentation for the 2nd, 3rd, ... line of
               a paragraph (sequence of soft-wrapped lines) */
    formatting_ostream& hanging_indent(int amount) {
        hangingIndent_ = amount;
        return *this;
    }
    int hanging_indent() const noexcept {
        return hangingIndent_;
    }

    /** @brief amount of blank lines between paragraphs */
    formatting_ostream& paragraph_spacing(int lines) {
        paragraphSpacing_ = lines;
        return *this;
    }
    int paragraph_spacing() const noexcept {
        return paragraphSpacing_;
    }

    /** @brief insert paragraph spacing
               if paragraph is at least 'lines' lines long */
    formatting_ostream& min_paragraph_lines_for_spacing(int lines) {
        paragraphSpacingThreshold_ = lines;
        return *this;
    }
    int min_paragraph_lines_for_spacing() const noexcept {
        return paragraphSpacingThreshold_;
    }

    /** @brief if set to true, newline characters will be ignored */
    formatting_ostream& ignore_newline_chars(bool yes) {
        ignoreInputNls_ = yes;
        return *this;
    }

    bool ignore_newline_chars() const noexcept {
        return ignoreInputNls_;
    }


    //---------------------------------------------------------------
    /* @brief insert 'n' spaces */
    void write_spaces(int n) {
        if(n < 1) return;
        os_ << string_type(size_type(n), ' ');
        curCol_ += n;
    }

    /* @brief go to new line, but continue current paragraph */
    void wrap_soft(int times = 1) {
        if(times < 1) return;
        if(times > 1) {
            os_ << string_type(size_type(times), '\n');
        } else {
            os_ << '\n';
        }
        curCol_ = 0;
        ++curParagraphLines_;
    }

    /* @brief go to new line, and start a new paragraph */
    void wrap_hard(int times = 1) {
        if(times < 1) return;

        if(paragraph_spacing() > 0 &&
           paragraph_lines() >= min_paragraph_lines_for_spacing())
        {
            times = paragraph_spacing() + 1;
        }

        if(times > 1) {
            os_ << string_type(size_type(times), '\n');
            curBlankLines_ += times - 1;
        } else {
            os_ << '\n';
        }
        if(at_begin_of_line()) {
            ++curBlankLines_;
        }
        curCol_ = 0;
        curParagraphLines_ = 1;
    }


    //---------------------------------------------------------------
    bool at_begin_of_line() const noexcept {
        return curCol_ <= current_line_begin();
    }
    int current_line_begin() const noexcept {
        return in_hanging_part_of_paragraph()
            ? firstCol_ + hangingIndent_
            : firstCol_;
    }

    int current_column() const noexcept {
        return curCol_;
    }

    int total_non_blank_lines() const noexcept {
        return totalNonBlankLines_;
    }
    int paragraph_lines() const noexcept {
        return curParagraphLines_;
    }
    int blank_lines_before_paragraph() const noexcept {
        return curBlankLines_;
    }


    //---------------------------------------------------------------
    template<class T>
    friend formatting_ostream&
    operator << (formatting_ostream& os, const T& x) {
        os.write(x);
        return os;
    }

    void flush() {
        os_.flush();
    }


private:
    bool in_hanging_part_of_paragraph() const noexcept {
        return hanging_indent() > 0 && paragraph_lines() > 1;
    }
    bool current_line_empty() const noexcept {
        return curCol_ < 1;
    }
    bool left_of_text_area() const noexcept {
        return curCol_ < current_line_begin();
    }
    bool right_of_text_area() const noexcept {
        return curCol_ > lastCol_;
    }
    int columns_left_in_line() const noexcept {
        return (std::max)(0, lastCol_ - (std::max)(current_line_begin(), curCol_));
    }

    void fix_indent() {
        if(left_of_text_area()) {
            const auto fst = current_line_begin();
            write_spaces(fst - curCol_);
            curCol_ = fst;
        }
    }

    static bool is_space(char_type c) {
        return std::isspace(static_cast<unsigned char>(c)) != 0;
    }

    template<class Iter>
    bool only_whitespace(Iter first, Iter last) const {
        return last == std::find_if_not(first, last,
                is_space);
    }

    /** @brief write any object */
    template<class T>
    void write(const T& x) {
        std::ostringstream ss;
        ss << x;
        write(std::move(ss).str());
    }

    /** @brief write a stringstream */
    void write(const std::ostringstream& s) {
        write(s.str());
    }

    /** @brief write a string */
    void write(const string_type& s) {
        if(ignore_newline_chars()) {
            auto line = s;
            std::replace(line.begin(), line.end(), char_type('\n'), char_type(' '));
            write_line(line.begin(), line.end());
        } else {
            write(s.begin(), s.end());
        }
    }

    /** @brief partition output into lines */
    template<class Iter>
    void write(Iter first, Iter last)
    {
        if(first == last) return;
        if(*first == '\n') {
            wrap_hard();
            ++first;
            if(first == last) return;
        }
        auto i = std::find(first, last, '\n');
        write_line(first, i);
        if(i != last) write(i, last);
    }

    /** @brief handle line wrapping due to column constraints */
    template<class Iter>
    void write_line(Iter first, Iter last)
    {
        if(first == last) return;
        if(only_whitespace(first, last)) return;

        if(right_of_text_area()) wrap_soft();

        if(at_begin_of_line()) {
            //discard whitespace, it we start a new line
            first = std::find_if(first, last,
                        [](char_type c) { return !is_space(c); });
            if(first == last) return;
        }

        const auto n = int(std::distance(first,last));
        const auto m = columns_left_in_line();
        //if text to be printed is too long for one line -> wrap
        if(n > m) {
            //break before word, if break is mid-word
            auto breakat = first + m;
            while(breakat > first && !is_space(*breakat)) --breakat;
            //could not find whitespace before word
            if(breakat == first && !is_space(*breakat)) {
                //-> continue in next line
                if(!at_begin_of_line()) {
                    wrap_soft();
                    write_line(first, last);
                    return;
                }
                //or try after the word, if it is too long for one line
                breakat = std::find_if(first+m, last, is_space);
            }
            if(breakat > first) {
                if(curCol_ < 1) ++totalNonBlankLines_;
                fix_indent();
                std::copy(first, breakat, std::ostream_iterator<char_type>(os_));
                curCol_ += int(std::distance(first, breakat));
                curBlankLines_ = 0;
            }
            if(breakat < last) {
                wrap_soft();
                write_line(breakat, last);
            }
        }
        else {
            if(curCol_ < 1) ++totalNonBlankLines_;
            fix_indent();
            std::copy(first, last, std::ostream_iterator<char_type>(os_));
            curCol_ += n;
            curBlankLines_ = 0;
        }
    }

    /** @brief write a single character */
    void write(char_type c)
    {
        if(c == '\n') {
            if(!ignore_newline_chars()) wrap_hard();
        }
        else {
            if(at_begin_of_line()) ++totalNonBlankLines_;
            fix_indent();
            os_ << c;
            ++curCol_;
        }
    }

    OStream& os_;
    int curCol_;
    int firstCol_;
    int lastCol_;
    int hangingIndent_;
    int paragraphSpacing_;
    int paragraphSpacingThreshold_;
    int curBlankLines_;
    int curParagraphLines_;
    int totalNonBlankLines_;
    bool ignoreInputNls_;
};



/*************************************************************************//**
 *
 * @brief adds the repeat count of a parameter to its label:
 *        exactly 3: "<x> <x> <x>",  2 to 5: "<x>{2,5}",  any number: "<x>..."
 *
 *****************************************************************************/
inline doc_string
repeated_label(const doc_string& label, const parameter& p,
               const doc_formatting& fmt)
{
    const int min = p.repeat_min();
    const int max = p.repeat_max();
    if(max < 2) return label;

    if(min == max) {
        auto all = label;
        for(int i = 1; i < max; ++i) all += fmt.param_separator() + label;
        return all;
    }
    if(p.repeat_unlimited()) {
        if(min < 2) return fmt.repeat_prefix() + label + fmt.repeat_postfix();
        return label + "{" + std::to_string(min) + ",}";
    }
    return label + "{" + std::to_string(min) + "," + std::to_string(max) + "}";
}


}




/*************************************************************************//**
 *
 * @brief   generates usage lines
 *
 * @details lazily evaluated
 *
 *****************************************************************************/
class usage_lines
{
public:
    using string = doc_string;

    usage_lines(const group& cli, string prefix = "",
                const doc_formatting& fmt = doc_formatting{})
    :
        cli_(cli), fmt_(fmt), prefix_(std::move(prefix))
    {
        if(!prefix_.empty()) prefix_ += ' ';
    }

    usage_lines(const group& cli, const doc_formatting& fmt):
        usage_lines(cli, "", fmt)
    {}

    usage_lines& ommit_outermost_group_surrounders(bool yes) {
        ommitOutermostSurrounders_ = yes;
        return *this;
    }
    bool ommit_outermost_group_surrounders() const {
        return ommitOutermostSurrounders_;
    }

    template<class OStream>
    inline friend OStream& operator << (OStream& os, const usage_lines& p) {
        p.write(os);
        return os;
    }

    string str() const {
        std::ostringstream os; os << *this; return os.str();
    }


private:
    using stream_t = detail::formatting_ostream<>;
    const group& cli_;
    doc_formatting fmt_;
    string prefix_;
    bool ommitOutermostSurrounders_ = false;


    //-----------------------------------------------------
    struct context {
        group::depth_first_traverser pos;
        std::stack<string> separators;
        std::stack<string> postfixes;
        std::stack<bool> anyLabels; //was anything written in current group?
        int level = 0;
        const group* outermost = nullptr;
        bool linestart = false;
        bool useOutermost = true;
        int line = 0;

        bool is_singleton() const noexcept {
            return linestart && pos.is_last_in_path();
        }
        bool is_alternative() const noexcept {
            return pos.parent().exclusive();
        }
    };


    /***************************************************************//**
     *
     * @brief writes usage text for command line parameters
     *
     *******************************************************************/
    template<class OStream>
    void write(OStream& os) const
    {
        detail::formatting_ostream<OStream> fos(os);
        fos.first_column(fmt_.first_column());
        fos.last_column(fmt_.last_column());

        auto hindent = int(prefix_.size());
        if(fos.first_column() + hindent >= int(0.4 * fos.text_width())) {
            hindent = fmt_.indent_size();
        }
        fos.hanging_indent(hindent);

        fos.paragraph_spacing(fmt_.paragraph_spacing());
        fos.min_paragraph_lines_for_spacing(2);
        fos.ignore_newline_chars(fmt_.ignore_newline_chars());

        context cur;
        cur.pos = cli_.begin_dfs();
        cur.linestart = true;
        cur.level = cur.pos.level();
        cur.outermost = &cli_;

        //nothing to print except for the prefix
        if(fmt_.hide_optional_in_usage() && !is_visible(cli_, false)) {
            cur.pos.invalidate();
        }

        write(fos, cur, prefix_);
    }


    /***************************************************************//**
     *
     * @brief writes usage text for command line parameters
     *
     * @param prefix   all that goes in front of current things to print
     *
     *******************************************************************/
    template<class OStream>
    void write(OStream& os, context cur, string prefix) const
    {
        if(!cur.pos) {
            os << prefix;
            return;
        }

        std::ostringstream buf;
        if(cur.linestart) buf << prefix;
        const auto initPos = buf.tellp();

        cur.level = cur.pos.level();

        if(cur.useOutermost) {
            //we cannot start outside of the outermost group
            //so we have to treat it separately
            start_group(buf, cur.pos.parent(), cur);
            if(!cur.pos) {
                os << buf.str();
                return;
            }
        }
        else {
            //don't visit siblings of starter node
            cur.pos.skip_siblings();
        }
        check_end_group(buf, cur);

        do {
            if(buf.tellp() > initPos) cur.linestart = false;
            if(!is_visible(*cur.pos, cur.pos.parent())) {
                cur.pos.next_sibling();
                check_end_group(buf, cur);
                continue;
            }
            if(!cur.anyLabels.empty()) {
                if(!cur.linestart && cur.anyLabels.top()) {
                    buf << cur.separators.top();
                }
                cur.anyLabels.top() = true;
            }
            if(cur.pos->is_group()) {
                if(!start_group(buf, cur.pos->as_group(), cur)) {
                    os << buf.str();
                    return;
                }
            }
            else {
                buf << param_label(cur.pos->as_param(), cur);
                ++cur.pos;
            }
            check_end_group(buf, cur);
        } while(cur.pos);

        os << buf.str();
    }


    /***************************************************************//**
     *
     * @brief handles pattern group surrounders and separators
     *        and alternative splitting
     *
     * @return false, if everything up to the end of the command line
     *         interface has already been written (split alternatives)
     *
     *******************************************************************/
    bool start_group(std::ostringstream& os,
                     const group& group, context& cur) const
    {
        //does cur.pos already point to a member or to group itself?
        //needed for special treatment of outermost group
        const bool alreadyInside = &(cur.pos.parent()) == &group;

        auto lbl = joined_label(group, cur);
        if(!lbl.empty()) {
            os << lbl;
            cur.linestart = false;
            //skip over entire group as its label has already been created
            if(alreadyInside) {
                cur.pos.next_after_siblings();
            } else {
                //'cur.level' must not be changed here: if this was the last
                //element, the surrounding groups still have to be closed
                cur.pos.next_sibling();
                return true;
            }
        }
        else {
            const bool splitAlternatives = group.exclusive() &&
                fmt_.split_alternatives() &&
                std::any_of(group.begin(), group.end(),
                    [this](const pattern& p) {
                        return int(p.param_count()) >= fmt_.alternatives_min_split_size();
                    });

            if(splitAlternatives) {
                cur.postfixes.push("");
                cur.anyLabels.push(false);
                cur.separators.push("");
                //recursively print alternative paths in decision-DAG
                //enter group?
                if(!alreadyInside) ++cur.pos;
                cur.linestart = true;
                cur.useOutermost = false;
                auto pfx = os.str();
                os.str("");
                //print paths in DAG starting at each group member
                for(std::size_t i = 0; i < group.size(); ++i) {
                    std::stringstream buf;
                    cur.outermost = cur.pos->is_group() ? &(cur.pos->as_group()) : nullptr;
                    write(buf, cur, pfx);
                    if(buf.tellp() > int(pfx.size())) {
                        os << buf.str();
                        const auto next = group.begin() +
                            group::const_iterator::difference_type(i+1);
                        if(std::any_of(next, group.end(),
                            [&](const pattern& p) { return is_visible(p, group); }))
                        {
                            if(cur.line > 0) {
                                os << string(static_cast<string::size_type>(
                                    (std::max)(0, fmt_.line_spacing())), '\n');
                            }
                            ++cur.line;
                            os << '\n';
                        }
                    }
                    cur.pos.next_sibling(); //do not descend into members
                }
                cur.pos.invalidate(); //signal end-of-path
                return false;
            }
            else {
                //pre & postfixes, separators
                auto surround = group_surrounders(group, cur);
                os << surround.first;
                cur.postfixes.push(std::move(surround.second));
                cur.anyLabels.push(false);
                cur.separators.push(group_separator(group, fmt_));
                //descend into group?
                if(!alreadyInside) ++cur.pos;
            }
        }
        cur.level = cur.pos.level();
        return true;
    }


    /***************************************************************//**
     *
     *******************************************************************/
    void check_end_group(std::ostringstream& os, context& cur) const
    {
        for(; cur.level > cur.pos.level(); --cur.level) {
            os << cur.postfixes.top();
            cur.postfixes.pop();
            cur.anyLabels.pop();
            cur.separators.pop();
        }
        cur.level = cur.pos.level();
    }


    /***************************************************************//**
     *
     * @brief returns false, if there is nothing to print
     *
     *******************************************************************/
    bool is_visible(const pattern& p, const group& parent) const
    {
        if(p.is_group()) return is_visible(p.as_group(), parent.exclusive());

        const auto& param = p.as_param();
        if(param.repeat_max() < 1) return false;
        if(param.flags().empty() && param.label().empty() &&
           fmt_.empty_label().empty()) return false;

        if(!fmt_.hide_optional_in_usage() || param.required()) return true;

        //alternatives and the leading flag of a sequence like [-n <times>]
        //are only optional as part of the surrounding group
        return parent.exclusive() ||
               (&p == &parent.front() && detail::is_option_led(parent));
    }

    //-----------------------------------------------------
    bool is_visible(const group& g, bool isAlternative) const
    {
        if(fmt_.hide_optional_in_usage() && !isAlternative) {
            if(detail::is_option_led(g)) return false;
            if(g.exclusive() &&
               std::all_of(g.begin(), g.end(), detail::is_optional)) return false;
        }
        return std::any_of(g.begin(), g.end(),
            [&](const pattern& c) { return is_visible(c, g); });
    }

    //-----------------------------------------------------
    /** @brief returns number of children that will be printed */
    group::size_type visible_count(const group& g) const
    {
        if(!fmt_.hide_optional_in_usage()) return g.size();
        return group::size_type(std::count_if(g.begin(), g.end(),
            [&](const pattern& c) { return is_visible(c, g); }));
    }


    /***************************************************************//**
     *
     * @brief makes usage label for one command line parameter
     *
     *******************************************************************/
    string param_label(const parameter& p, const context& cur) const
    {
        const auto& parent = cur.pos.parent();

        const bool startsOptionalSequence =
            cur.pos.is_first_in_parent() && detail::is_option_led(parent);

        const bool outermost =
            ommitOutermostSurrounders_ && cur.outermost == &parent;

        const bool showopt = !cur.is_alternative() && !p.required()
            && !startsOptionalSequence && !outermost;

        const bool showrep = p.repeatable();

        //optional positional values: "[<values>...]"
        const bool repInside = showopt &&
            ((p.blocking() && p.flags().empty()) ||
             p.repeat_min() == p.repeat_max());

        string lbl;

        const auto& flags = p.flags();
        if(!flags.empty()) {
            const int n = (std::min)(fmt_.max_flags_per_param_in_usage(),
                                   int(flags.size()));

            const bool surrAlt = n > 1 && !showopt && !cur.is_singleton();

            if(surrAlt) lbl += fmt_.alternative_flags_prefix();
            bool sep = false;
            for(int i = 0; i < n; ++i) {
                if(sep) {
                    if(cur.is_singleton())
                        lbl += fmt_.alternative_group_separator();
                    else
                        lbl += fmt_.flag_separator();
                }
                lbl += flags[static_cast<arg_list::size_type>(i)];
                sep = true;
            }
            if(surrAlt) lbl += fmt_.alternative_flags_postfix();
        }
        else {
             if(!p.label().empty()) {
                 lbl += fmt_.label_prefix()
                     + p.label()
                     + fmt_.label_postfix();
             } else if(!fmt_.empty_label().empty()) {
                 lbl += fmt_.label_prefix()
                     + fmt_.empty_label()
                     + fmt_.label_postfix();
             } else {
                 return "";
             }
        }

        if(showrep && repInside) lbl = detail::repeated_label(lbl, p, fmt_);
        if(showopt) lbl = fmt_.optional_prefix() + lbl + fmt_.optional_postfix();
        if(showrep && !repInside) lbl = detail::repeated_label(lbl, p, fmt_);

        return lbl;
    }


    /***************************************************************//**
     *
     * @brief prints flags in one group in a merged fashion
     *
     *******************************************************************/
    string joined_label(const group& g, const context& cur) const
    {
        if(!fmt_.merge_alternative_flags_with_common_prefix() &&
           !fmt_.merge_joinable_with_common_prefix()) return "";

        //merged labels can't show which of the flags is repeatable
        const bool mergeable = std::all_of(g.begin(), g.end(),
            [](const pattern& p){
                return p.is_param() && !p.as_param().flags().empty() &&
                       !p.repeatable();
            });

        if(!mergeable) return "";

        const bool surround =
            !(ommitOutermostSurrounders_ && cur.outermost == &g);

        auto pfx = g.common_flag_prefix();
        if(pfx.empty()) return "";

        //flags of parameters without a common prefix are not part of 'pfx'
        if(!std::all_of(g.begin(), g.end(), [&](const pattern& p) {
                return str::has_prefix(p.as_param().flags().front(), pfx);
            })) return "";

        string before;
        string after;
        if(surround && g.all_optional()) {
            before = fmt_.optional_prefix();
            after  = fmt_.optional_postfix();
        }
        else if(surround && g.repeatable()) {
            before = fmt_.group_prefix();
            after  = fmt_.group_postfix();
        }
        if(surround && g.repeatable()) {
            before = fmt_.repeat_prefix() + before;
            after += fmt_.repeat_postfix();
        }

        const auto n = pfx.size();
        if(g.exclusive() &&
           fmt_.merge_alternative_flags_with_common_prefix())
        {
            string lbl = before + pfx + fmt_.alternatives_prefix();
            bool first = true;
            for(const auto& p : g) {
                if(is_visible(p, g)) {
                    if(first)
                        first = false;
                    else
                        lbl += fmt_.alternative_param_separator();
                    lbl += p.as_param().flags().front().substr(n);
                }
            }
            return lbl + fmt_.alternatives_postfix() + after;
        }
        //no alternatives, but joinable flags
        else if(g.joinable() &&
            fmt_.merge_joinable_with_common_prefix())
        {
            const bool allSingleChar = std::all_of(g.begin(), g.end(),
                [&](const pattern& p){
                    return p.is_param() &&
                        p.as_param().flags().front().substr(n).size() == 1;
                });

            if(allSingleChar) {
                string lbl = before + pfx;
                for(const auto& p : g) {
                    if(is_visible(p, g))
                        lbl += p.as_param().flags().front().substr(n);
                }
                return lbl + after;
            }
        }

        return "";
    }


    /***************************************************************//**
     *
     * @return true, if surrounding sequence will be marked as optional
     *
     *******************************************************************/
    static bool
    starts_optional_sequence(const context& cur, const group& group)
    {
        const auto& parent = cur.pos.parent();
        return &parent != &group && cur.pos.is_first_in_parent() &&
               detail::is_option_led(parent);
    }

    /***************************************************************//**
     *
     * @return true, if surrounding alternatives will be marked as optional
     *
     *******************************************************************/
    static bool
    in_optional_alternatives(const context& cur, const group& group)
    {
        const auto& parent = cur.pos.parent();
        return &parent != &group && &group != cur.outermost && parent.exclusive() &&
            std::all_of(parent.begin(), parent.end(), detail::is_optional);
    }


    /***************************************************************//**
     *
     * @return symbols with which to surround a group
     *
     *******************************************************************/
    std::pair<string,string>
    group_surrounders(const group& group, const context& cur) const
    {
        string prefix;
        string postfix;

        const bool isOutermost = &group == cur.outermost;
        if(isOutermost && ommitOutermostSurrounders_)
            return {string{}, string{}};

        if(group.exclusive()) {
            if(std::all_of(group.begin(), group.end(), detail::is_optional) &&
               !starts_optional_sequence(cur, group))
            {
                prefix  = fmt_.optional_prefix();
                postfix = fmt_.optional_postfix();
                if(group.all_flagless()) {
                    prefix  += fmt_.label_prefix();
                    postfix = fmt_.label_postfix() + postfix;
                }
            } else if(group.all_flagless()) {
                prefix  = fmt_.label_prefix();
                postfix = fmt_.label_postfix();
            } else if(!cur.is_singleton() || !isOutermost) {
                prefix  = fmt_.alternatives_prefix();
                postfix = fmt_.alternatives_postfix();
            }
        }
        else if(detail::is_option_led(group) && !in_optional_alternatives(cur, group))
        {
            prefix  = fmt_.optional_prefix();
            postfix = fmt_.optional_postfix();
        }
        else if(visible_count(group) > 1 && cur.is_alternative() &&
                &group != cur.outermost)
        {
            prefix  = fmt_.group_prefix();
            postfix = fmt_.group_postfix();
        }
        else if(!group.exclusive() &&
            group.joinable() && !cur.linestart)
        {
            prefix  = fmt_.joinable_prefix();
            postfix = fmt_.joinable_postfix();
        }

        if(group.repeatable()) {
            if(prefix.empty()) prefix = fmt_.group_prefix();
            prefix = fmt_.repeat_prefix() + prefix;
            if(postfix.empty()) postfix = fmt_.group_postfix();
            postfix += fmt_.repeat_postfix();
        }

        return {std::move(prefix), std::move(postfix)};
    }


    /***************************************************************//**
     *
     * @return symbol that separates members of a group
     *
     *******************************************************************/
    static string
    group_separator(const group& group, const doc_formatting& fmt)
    {
        const bool only1ParamPerMember = std::all_of(group.begin(), group.end(),
            [](const pattern& p) { return p.param_count() < 2; });

        if(only1ParamPerMember) {
            if(group.exclusive()) {
                return fmt.alternative_param_separator();
            } else {
                return fmt.param_separator();
            }
        }
        else { //there is at least one large group inside
            if(group.exclusive()) {
                return fmt.alternative_group_separator();
            } else {
                return fmt.group_separator();
            }
        }
    }
};




/*************************************************************************//**
 *
 * @brief   generates parameter and group documentation from docstrings
 *
 * @details lazily evaluated
 *
 *****************************************************************************/
class documentation
{
public:
    using string          = doc_string;
    using filter_function = std::function<bool(const parameter&)>;

    documentation(const group& cli,
                  const doc_formatting& fmt = doc_formatting{},
                  filter_function filter = param_filter{})
    :
        cli_(cli), fmt_{fmt}, usgFmt_{fmt}, filter_{std::move(filter)}
    {
        //necessary, because we re-use "usage_lines" to generate
        //labels for documented groups
        usgFmt_.max_flags_per_param_in_usage(
            usgFmt_.max_flags_per_param_in_doc());
        usgFmt_.hide_optional_in_usage(false);
    }

    documentation(const group& cli, filter_function filter) :
        documentation{cli, doc_formatting{}, std::move(filter)}
    {}

    documentation(const group& cli, const param_filter& filter) :
        documentation{cli, doc_formatting{},
                      [filter](const parameter& p) { return filter(p); }}
    {}

    template<class OStream>
    inline friend OStream& operator << (OStream& os, const documentation& p) {
        p.write(os);
        return os;
    }

    string str() const {
        std::ostringstream os;
        write(os);
        return os.str();
    }


private:
    using dfs_traverser = group::depth_first_traverser;

    const group& cli_;
    doc_formatting fmt_;
    doc_formatting usgFmt_;
    filter_function filter_;
    enum class paragraph { param, group };

    /** @brief (label, docstring) of all entries that were already printed */
    using entries = std::vector<std::pair<string,string>>;


    /***************************************************************//**
     *
     * @brief writes documentation to output stream
     *
     *******************************************************************/
     template<class OStream>
     void write(OStream& os) const {
        detail::formatting_ostream<OStream> fos(os);
        fos.first_column(fmt_.first_column());
        fos.last_column(fmt_.last_column());
        fos.hanging_indent(0);
        fos.paragraph_spacing(0);
        fos.ignore_newline_chars(fmt_.ignore_newline_chars());
        entries printed;
        print_doc(fos, cli_, 0, printed);
     }


    /***************************************************************//**
     *
     * @brief writes full documentation text for command line parameters
     *
     *******************************************************************/
    template<class OStream>
    void print_doc(detail::formatting_ostream<OStream>& os,
                   const group& cli, int indentLvl, entries& printed) const
    {
        if(cli.empty()) return;

        //if group itself doesn't have docstring
        if(cli.doc().empty()) {
            for(const auto& p : cli) {
                print_doc(os, p, indentLvl, printed);
            }
        }
        else { //group itself does have docstring
            const bool anyDocInside = std::any_of(cli.begin(), cli.end(), any_doc);

            if(anyDocInside) { //group docstring as title, then child entries
                if(std::none_of(cli.begin(), cli.end(),
                    [&](const pattern& p){ return is_printed(p, printed); })) return;

                handle_spacing(os, paragraph::group, indentLvl);
                os << cli.doc();
                for(const auto& p : cli) {
                    print_doc(os, p, indentLvl + 1, printed);
                }
            }
            else { //group label first then group docstring
                const auto lbl = group_label(cli);
                if(!is_new(lbl, cli.doc(), printed)) return;

                handle_spacing(os, paragraph::param, indentLvl);
                print_entry(os, lbl, cli.doc());
                printed.emplace_back(lbl, cli.doc());
            }
        }
    }

    //-----------------------------------------------------
    string group_label(const group& g) const
    {
        auto lbl = usage_lines(g, usgFmt_)
                   .ommit_outermost_group_surrounders(true).str();
        str::trim(lbl);
        return lbl;
    }

    //-----------------------------------------------------
    /** @brief returns false, if entry should not be printed (again) */
    bool is_new(const string& label, const string& docstr,
                const entries& printed) const
    {
        return !fmt_.hide_duplicates_in_doc() ||
            std::find(printed.begin(), printed.end(),
                      entries::value_type{label, docstr}) == printed.end();
    }


    /***************************************************************//**
     *
     * @brief returns true, if pattern or any of its children has a docstring
     *
     *******************************************************************/
    static bool any_doc(const pattern& p)
    {
        if(!p.doc().empty()) return true;
        return p.is_group() &&
            std::any_of(p.as_group().begin(), p.as_group().end(), any_doc);
    }

    /** @brief returns true, if there will be any output */
    bool is_printed(const pattern& p, const entries& printed) const
    {
        if(p.is_param()) return is_printed(p.as_param(), printed);
        const auto& g = p.as_group();
        if(!g.doc().empty() && std::none_of(g.begin(), g.end(), any_doc)) {
            return is_new(group_label(g), g.doc(), printed);
        }
        return std::any_of(g.begin(), g.end(),
            [&](const pattern& c) { return is_printed(c, printed); });
    }

    bool is_printed(const parameter& p, const entries& printed) const
    {
        return p.repeat_max() > 0 && filter_(p) &&
               is_new(param_label(p, fmt_), p.doc(), printed);
    }


    /***************************************************************//**
     *
     * @brief writes documentation text for one group or parameter
     *
     *******************************************************************/
    template<class OStream>
    void print_doc(detail::formatting_ostream<OStream>& os,
                   const pattern& ptrn, int indentLvl, entries& printed) const
    {
        if(ptrn.is_group()) {
            print_doc(os, ptrn.as_group(), indentLvl, printed);
        }
        else {
            const auto& p = ptrn.as_param();
            if(!is_printed(p, printed)) return;

            handle_spacing(os, paragraph::param, indentLvl);
            const auto lbl = param_label(p, fmt_);
            print_entry(os, lbl, p.doc());
            printed.emplace_back(lbl, p.doc());
        }
    }

    /***************************************************************//**
     *
     * @brief handles line and paragraph spacings
     *
     *******************************************************************/
    template<class OStream>
    void handle_spacing(detail::formatting_ostream<OStream>& os,
                        paragraph p, int indentLvl) const
    {
        const auto oldIndent = os.first_column();
        const auto indent = fmt_.first_column() + indentLvl * fmt_.indent_size();

        if(os.total_non_blank_lines() < 1) {
            os.first_column(indent);
            return;
        }

        if(os.paragraph_lines() > 1 || indent < oldIndent) {
            os.wrap_hard(fmt_.paragraph_spacing() + 1);
        } else {
            os.wrap_hard();
        }

        if(p == paragraph::group) {
            if(os.blank_lines_before_paragraph() < fmt_.paragraph_spacing()) {
                os.wrap_hard(fmt_.paragraph_spacing() - os.blank_lines_before_paragraph());
            }
        }
        else if(os.blank_lines_before_paragraph() < fmt_.line_spacing()) {
            os.wrap_hard(fmt_.line_spacing() - os.blank_lines_before_paragraph());
        }
        os.first_column(indent);
    }

    /*********************************************************************//**
     *
     * @brief prints one entry = label + docstring
     *
     ************************************************************************/
    template<class OStream>
    void print_entry(detail::formatting_ostream<OStream>& os,
                     const string& label, const string& docstr) const
    {
        if(label.empty()) return;

        os << label;

        if(!docstr.empty()) {
            if(os.current_column() >= fmt_.doc_column()) os.wrap_soft();
            const auto oldcol = os.first_column();
            os.first_column(fmt_.doc_column());
            os << docstr;
            os.first_column(oldcol);
        }
    }


    /*********************************************************************//**
     *
     * @brief makes label for one parameter
     *
     ************************************************************************/
    static doc_string
    param_label(const parameter& param, const doc_formatting& fmt)
    {
        doc_string lbl;

        const auto& flags = param.flags();
        if(!flags.empty()) {
            lbl += flags[0];
            const int n = (std::min)(fmt.max_flags_per_param_in_doc(),
                                   int(flags.size()));
            for(int i = 1; i < n; ++i) {
                lbl += fmt.flag_separator() +
                       flags[static_cast<arg_list::size_type>(i)];
            }
        }
        else if(!param.label().empty() || !fmt.empty_label().empty()) {
            lbl += fmt.label_prefix();
            if(!param.label().empty()) {
                lbl += param.label();
            } else {
                lbl += fmt.empty_label();
            }
            lbl += fmt.label_postfix();
        }

        return param.repeatable() ? detail::repeated_label(lbl, param, fmt) : lbl;
    }

};




/*************************************************************************//**
 *
 * @brief stores strings for man page sections
 *
 *****************************************************************************/
class man_page
{
public:
    //---------------------------------------------------------------
    using string = doc_string;

    //---------------------------------------------------------------
    /** @brief man page section */
    class section {
    public:
        using string = doc_string;

        section(string stitle, string scontent):
            title_{std::move(stitle)}, content_{std::move(scontent)}
        {}

        const string& title()   const noexcept { return title_; }
        const string& content() const noexcept { return content_; }

    private:
        string title_;
        string content_;
    };

private:
    using section_store = std::vector<section>;

public:
    //---------------------------------------------------------------
    using value_type     = section;
    using const_iterator = section_store::const_iterator;
    using size_type      = section_store::size_type;


    //---------------------------------------------------------------
    man_page&
    append_section(string title, string content)
    {
        sections_.emplace_back(std::move(title), std::move(content));
        return *this;
    }
    //-----------------------------------------------------
    man_page&
    prepend_section(string title, string content)
    {
        sections_.emplace(sections_.begin(),
                          std::move(title), std::move(content));
        return *this;
    }


    //---------------------------------------------------------------
    const section& operator [] (size_type index) const noexcept {
        return sections_[index];
    }

    //---------------------------------------------------------------
    size_type size() const noexcept { return sections_.size(); }

    bool empty() const noexcept { return sections_.empty(); }


    //---------------------------------------------------------------
    const_iterator begin() const noexcept { return sections_.begin(); }
    const_iterator end()   const noexcept { return sections_.end(); }


    //---------------------------------------------------------------
    man_page& program_name(const string& n) {
        progName_ = n;
        return *this;
    }
    man_page& program_name(string&& n) {
        progName_ = std::move(n);
        return *this;
    }
    const string& program_name() const noexcept {
        return progName_;
    }


    //---------------------------------------------------------------
    man_page& section_row_spacing(int rows) {
        sectionSpc_ = rows > 0 ? rows : 0;
        return *this;
    }
    int section_row_spacing() const noexcept { return sectionSpc_; }


private:
    int sectionSpc_ = 1;
    section_store sections_;
    string progName_;
};



/*************************************************************************//**
 *
 * @brief generates man sections from command line parameters
 *        with sections "synopsis" and "options"
 *
 *****************************************************************************/
inline man_page
make_man_page(const group& cli,
              doc_string progname = "",
              const doc_formatting& fmt = doc_formatting{})
{
    man_page man;
    man.append_section("SYNOPSIS", usage_lines(cli,progname,fmt).str());
    man.append_section("OPTIONS", documentation(cli,fmt).str());
    return man;
}



/*************************************************************************//**
 *
 * @brief   generates man page based on command line parameters
 *
 *****************************************************************************/
template<class OStream>
OStream&
operator << (OStream& os, const man_page& man)
{
    bool first = true;
    const auto secSpc = doc_string(static_cast<doc_string::size_type>(
        (std::max)(0, man.section_row_spacing() + 1)), '\n');
    for(const auto& section : man) {
        if(!section.content().empty()) {
            if(first) first = false; else os << secSpc;
            if(!section.title().empty()) os << section.title() << '\n';
            os << section.content();
        }
    }
    os << '\n';
    return os;
}





/*************************************************************************//**
 *
 * @brief printing methods for debugging command line interfaces
 *
 *****************************************************************************/
namespace debug {


/*************************************************************************//**
 *
 * @brief prints first flag or value label of a parameter
 *
 *****************************************************************************/
inline doc_string doc_label(const parameter& p)
{
    if(!p.flags().empty()) return p.flags().front();
    if(!p.label().empty()) return p.label();
    return doc_string{"<?>"};
}

inline doc_string doc_label(const group&)
{
    return "<group>";
}

inline doc_string doc_label(const pattern& p)
{
    return p.is_group() ? doc_label(p.as_group()) : doc_label(p.as_param());
}


/*************************************************************************//**
 *
 * @brief prints parsing result
 *
 *****************************************************************************/
template<class OStream>
void print(OStream& os, const parsing_result& result)
{
    for(const auto& m : result) {
        os << "#" << m.index() << " " << m.arg() << " -> ";
        auto p = m.param();
        if(p) {
            os << doc_label(*p) << " \t";
            if(m.repeat() > 0) {
                os << (m.bad_repeat() ? "[bad repeat " : "[repeat ")
                   <<  m.repeat() << "]";
            }
            if(m.blocked())  os << " [blocked]";
            if(m.conflict()) os << " [conflict]";
            os << '\n';
        }
        else {
            os << " [unmapped]\n";
        }
    }

    for(const auto& m : result.missing()) {
        auto p = m.param();
        if(p) {
            os << doc_label(*p) << " \t";
            os << " [missing after " << m.after_index() << "]\n";
        }
    }
}


/*************************************************************************//**
 *
 * @brief prints parameter label and some properties
 *
 *****************************************************************************/
template<class OStream>
void print(OStream& os, const parameter& p)
{
    if(p.greedy()) os << '!';
    if(p.blocking()) os << '~';
    if(!p.required()) os << '[';
    os << doc_label(p);
    if(p.repeat_unlimited() && p.repeat_min() < 2) {
        os << "...";
    }
    else if(p.repeatable()) {
        os << '{' << p.repeat_min() << ',';
        if(!p.repeat_unlimited()) os << p.repeat_max();
        os << '}';
    }
    if(!p.required()) os << "]";
}


//-------------------------------------------------------------------
template<class OStream>
void print(OStream& os, const group& g, int level = 0);


/*************************************************************************//**
 *
 * @brief prints group or parameter; uses indentation
 *
 *****************************************************************************/
template<class OStream>
void print(OStream& os, const pattern& param, int level = 0)
{
    if(param.is_group()) {
        print(os, param.as_group(), level);
    }
    else {
        os << doc_string(static_cast<doc_string::size_type>(4*level), ' ');
        print(os, param.as_param());
        os << '\n';
    }
}


/*************************************************************************//**
 *
 * @brief prints group and its contents; uses indentation
 *
 *****************************************************************************/
template<class OStream>
void print(OStream& os, const group& g, int level)
{
    auto indent = doc_string(static_cast<doc_string::size_type>(4*level), ' ');
    os << indent;
    if(g.blocking()) os << '~';
    if(g.joinable()) os << 'J';
    os << (g.exclusive() ? "(|\n" : "(\n");
    for(const auto& p : g) {
        print(os, p, level+1);
    }
    os << indent << (g.exclusive() ? "|)" : ")");
    if(g.repeatable()) os << "...";
    os << '\n';
}


} // namespace debug
} //namespace clipp

#endif

