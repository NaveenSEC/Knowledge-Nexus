// Topic 26 - C++23                                __cplusplus == 202302L
// ------------------------------------------------
//   std::expected<T, E>       value OR error, no exceptions (great for embedded/AUTOSAR-style code)
//   std::print / println      formatted output without iostream
//   deducing this             void f(this Self& self)
//   if consteval, std::unreachable, std::to_underlying, [[assume]]
//   std::ranges::to, views::zip / enumerate / chunk / slide, std::mdspan, std::flat_map, std::generator
//   multidimensional subscript a[i, j], size_t literal 10uz, #elifdef, #warning
// Compilers: GCC 13/14+, Clang 17/18+ (with libc++ or libstdc++), MSVC 17.x with /std:c++latest.
// Every feature below is checked with its feature-test macro, so this file compiles everywhere
// and reports what your compiler supports.
#include "topics.hpp"

#include <utility>
#include <version>
#include <vector>
#if defined(__cpp_lib_expected)
#include <expected>
#endif
#if defined(__cpp_lib_ranges_to_container)
#include <ranges>
#endif

namespace {
enum class Gear : unsigned char { P, R, N, D };

#if defined(__cpp_lib_expected)
enum class ParseError { Empty, NotHex };
std::expected<int, ParseError> parse_hex(std::string_view s) {
    if (s.empty()) return std::unexpected(ParseError::Empty);
    int v = 0;
    for (char ch : s) {
        int d = (ch >= '0' && ch <= '9') ? ch - '0' : (ch >= 'A' && ch <= 'F') ? ch - 'A' + 10 : -1;
        if (d < 0) return std::unexpected(ParseError::NotHex);
        v = v * 16 + d;
    }
    return v;
}
#endif

#if defined(__cpp_explicit_this_parameter)
struct Counter {
    int n = 0;
    auto& inc(this auto& self) { ++self.n; return self; }   // deducing this: chainable without CRTP
};
#endif
}  // namespace

void topic_26_cpp23() {
    learn::title("26 C++23");
    using learn::sub;
    int available = 0;

    sub("std::expected");
#if defined(__cpp_lib_expected)
    auto ok = parse_hex("7E0");
    auto bad = parse_hex("XYZ");
    EXPECT(ok && *ok == 0x7E0 && !bad && bad.error() == ParseError::NotHex);
    ++available;
#else
    std::cout << "  not available in this standard library\n";
#endif

    sub("std::to_underlying");
#if defined(__cpp_lib_to_underlying)
    EXPECT(std::to_underlying(Gear::D) == 3);
    ++available;
#else
    std::cout << "  not available\n";
#endif

    sub("deducing this");
#if defined(__cpp_explicit_this_parameter)
    Counter c;
    c.inc().inc();
    EXPECT(c.n == 2);
    ++available;
#else
    std::cout << "  not supported by this compiler\n";
#endif

    sub("std::ranges::to");
#if defined(__cpp_lib_ranges_to_container)
    auto squares = std::views::iota(1, 5) | std::views::transform([](int x) { return x * x; }) | std::ranges::to<std::vector>();
    EXPECT(squares.back() == 16);
    ++available;
#else
    std::cout << "  not available\n";
#endif

    sub("if consteval");
#if defined(__cpp_if_consteval)
    auto where = []() constexpr { if consteval { return 1; } else { return 2; } };
    EXPECT(where() == 2);                                    // called at run time here
    ++available;
#else
    std::cout << "  not supported\n";
#endif

    std::cout << "  C++23 features available here: " << available << " of 5, __cplusplus = " << __cplusplus << "L\n";
    EXPECT(available >= 0);
}
