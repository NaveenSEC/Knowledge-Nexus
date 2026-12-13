// Topic 17 - Casts, enum class, constexpr, type traits
// ----------------------------------------------------
//   static_cast       checked-at-compile-time conversions (int<->double, base->derived when you KNOW)
//   dynamic_cast      run-time checked down-cast of polymorphic types (nullptr on failure)
//   const_cast        add/remove const (only legal to write if the object wasn't really const)
//   reinterpret_cast  raw bit reinterpretation (registers, byte views); avoid; use std::bit_cast
//   C-style (T)x      tries all of the above silently - avoid in C++
//
//   enum class: scoped, no implicit conversion to int (safer than plain enum)
//   constexpr: can be evaluated at compile time; consteval (C++20): MUST be
//   static_assert + <type_traits>: check properties of types at compile time
#include "topics.hpp"

#include <bit>
#include <cstdint>
#include <type_traits>

namespace {
enum class Gear : std::uint8_t { Park, Reverse, Neutral, Drive };
enum class Flags : unsigned { None = 0, Ready = 1, Error = 2, Busy = 4 };
constexpr Flags operator|(Flags a, Flags b) { return static_cast<Flags>(static_cast<unsigned>(a) | static_cast<unsigned>(b)); }
constexpr bool has(Flags set, Flags f) { return (static_cast<unsigned>(set) & static_cast<unsigned>(f)) != 0; }

constexpr std::uint32_t crc_table_entry(std::uint32_t i) {        // computed by the compiler
    for (int b = 0; b < 8; ++b) i = (i >> 1) ^ (0xEDB88320u & (0u - (i & 1u)));
    return i;
}
consteval int must_be_compile_time(int x) { return x * 2; }

template <typename T>
std::string kind_of() {
    if constexpr (std::is_integral_v<T>) return std::is_signed_v<T> ? "signed integer" : "unsigned integer";
    else if constexpr (std::is_floating_point_v<T>) return "floating point";
    else if constexpr (std::is_pointer_v<T>) return "pointer";
    else return "other";
}

struct Base { virtual ~Base() = default; };
struct Derived : Base { int extra = 7; };
}  // namespace

static_assert(crc_table_entry(1) == 0x77073096u, "first CRC-32 table value");
static_assert(sizeof(Gear) == 1);
static_assert(std::is_trivially_copyable_v<std::uint32_t>);

void topic_17_casts_types_constexpr() {
    using learn::sub;
    learn::title("17 Casts, enum class, constexpr");

    sub("static_cast");
    double ratio = 7.9;
    int whole = static_cast<int>(ratio);
    EXPECT(whole == 7);

    sub("dynamic_cast");
    Derived d;
    Base& b = d;
    auto* back = dynamic_cast<Derived*>(&b);
    EXPECT(back && back->extra == 7);

    sub("std::bit_cast instead of reinterpret_cast for type punning");
    auto bits = std::bit_cast<std::uint32_t>(1.0f);
    std::cout << "  1.0f bits = 0x" << std::hex << bits << std::dec << '\n';
    EXPECT(bits == 0x3F800000u);

    sub("const_cast (only for APIs that forgot const)");
    std::string s = "abc";
    const std::string& cref = s;
    const_cast<std::string&>(cref)[0] = 'A';         // OK: s itself is not const
    EXPECT(s == "Abc");

    sub("enum class");
    Gear g = Gear::Drive;
    // int n = g;   -> compile error: no implicit conversion
    std::cout << "  Drive = " << static_cast<int>(g) << '\n';
    Flags f = Flags::Ready | Flags::Busy;
    EXPECT(has(f, Flags::Busy) && !has(f, Flags::Error));

    sub("constexpr / consteval / if constexpr");
    constexpr int twice = must_be_compile_time(21);
    std::cout << "  consteval result " << twice << "; kinds: " << kind_of<int>() << ", " << kind_of<unsigned>() << ", "
              << kind_of<double>() << ", " << kind_of<char*>() << '\n';
    EXPECT(twice == 42 && kind_of<float>() == "floating point");
}
