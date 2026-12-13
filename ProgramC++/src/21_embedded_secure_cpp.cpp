// Topic 21 - Embedded and secure C++
// ----------------------------------
// C++ on microcontrollers and in safety/security code (AUTOSAR C++14, MISRA C++:2023, CERT C++):
//   - No heap after start-up: std::array, fixed-capacity containers, placement in static storage
//   - Compile-time work: constexpr tables (in flash), static_assert on sizes and layouts
//   - Strong types instead of raw ints: Millivolts{3300} cannot be passed where Milliamps is expected
//   - Bounds-checked access: std::span, .at(), checked narrowing
//   - Overflow-checked arithmetic before using values as sizes
//   - Often built with -fno-exceptions -fno-rtti: errors returned as values (std::optional / expected)
//   - Wipe secrets: std::fill + volatile, or platform SecureZeroMemory / explicit_bzero
//   - Memory-mapped register access via a small typed wrapper
#include "topics.hpp"

#include <array>
#include <cstdint>
#include <limits>
#include <optional>
#include <span>

namespace {
template <typename Tag>
struct Strong {                                   // strong typedef
    std::int32_t value;
    constexpr explicit Strong(std::int32_t v) : value(v) {}
    constexpr Strong operator+(Strong o) const { return Strong{value + o.value}; }
    constexpr bool operator==(const Strong&) const = default;
};
using Millivolts = Strong<struct MillivoltsTag>;
using Milliamps = Strong<struct MilliampsTag>;

constexpr Millivolts battery_ok_threshold{11500};
bool battery_ok(Millivolts v) { return v.value >= battery_ok_threshold.value; }
// battery_ok(Milliamps{12000});   -> compile error: wrong unit

constexpr auto make_crc8_table() {                // generated at compile time, stored as const data
    std::array<std::uint8_t, 256> t{};
    for (unsigned i = 0; i < 256; ++i) {
        std::uint8_t c = static_cast<std::uint8_t>(i);
        for (int b = 0; b < 8; ++b) c = static_cast<std::uint8_t>((c & 0x80u) ? (c << 1) ^ 0x1Du : (c << 1));
        t[i] = c;
    }
    return t;
}
constexpr auto kCrc8 = make_crc8_table();
static_assert(kCrc8[1] == 0x1D);

std::uint8_t crc8_j1850(std::span<const std::uint8_t> data) {
    std::uint8_t crc = 0xFF;
    for (auto byte : data) crc = kCrc8[static_cast<std::uint8_t>(crc ^ byte)];
    return static_cast<std::uint8_t>(crc ^ 0xFF);
}

std::optional<std::size_t> checked_mul(std::size_t a, std::size_t b) {
    if (b != 0 && a > std::numeric_limits<std::size_t>::max() / b) return std::nullopt;
    return a * b;
}

template <typename To, typename From>
std::optional<To> narrow(From v) {                // like gsl::narrow but without exceptions
    auto r = static_cast<To>(v);
    if (static_cast<From>(r) != v || ((r < To{}) != (v < From{}))) return std::nullopt;
    return r;
}

class Reg32 {                                     // typed register wrapper (address would be fixed on an MCU)
public:
    explicit Reg32(volatile std::uint32_t& r) : r_(r) {}
    void set(std::uint32_t mask) { r_ = r_ | mask; }
    void clear(std::uint32_t mask) { r_ = r_ & ~mask; }
    [[nodiscard]] bool test(std::uint32_t mask) const { return (r_ & mask) != 0; }
private:
    volatile std::uint32_t& r_;
};

void secure_wipe(std::span<std::uint8_t> secret) {
    volatile std::uint8_t* p = secret.data();
    for (std::size_t i = 0; i < secret.size(); ++i) p[i] = 0;
}

template <std::size_t N>
class FixedString {                                // no heap, truncation reported
public:
    bool assign(std::string_view s) {
        if (s.size() >= N) return false;
        std::copy(s.begin(), s.end(), buf_.begin());
        buf_[s.size()] = '\0';
        len_ = s.size();
        return true;
    }
    std::string_view view() const { return {buf_.data(), len_}; }
private:
    std::array<char, N> buf_{};
    std::size_t len_ = 0;
};
}  // namespace

void topic_21_embedded_secure_cpp() {
    using learn::sub;
    learn::title("21 Embedded and secure C++");

    sub("strong types prevent unit mix-ups");
    EXPECT(battery_ok(Millivolts{12600}) && !battery_ok(Millivolts{10900}));

    sub("compile-time CRC table");
    const std::array<std::uint8_t, 9> check{'1', '2', '3', '4', '5', '6', '7', '8', '9'};
    std::cout << "  CRC-8 SAE J1850(\"123456789\") = 0x" << std::hex << +crc8_j1850(check) << std::dec << '\n';
    EXPECT(crc8_j1850(check) == 0x4B);

    sub("checked arithmetic and narrowing");
    EXPECT(!checked_mul(std::numeric_limits<std::size_t>::max() / 2, 4).has_value());
    EXPECT(checked_mul(1000, 1000).value() == 1000000);
    EXPECT(narrow<std::uint8_t>(200).has_value() && !narrow<std::uint8_t>(300).has_value() && !narrow<std::uint8_t>(-1).has_value());

    sub("register wrapper");
    volatile std::uint32_t fake_reg = 0;
    Reg32 ctrl(fake_reg);
    ctrl.set(1u << 0 | 1u << 3);
    ctrl.clear(1u << 0);
    EXPECT(fake_reg == 0x8u && ctrl.test(1u << 3));

    sub("no-heap string and secret wiping");
    FixedString<8> id;
    EXPECT(id.assign("ECU-01") && !id.assign("much too long"));
    EXPECT(id.view() == "ECU-01");
    std::array<std::uint8_t, 16> key{};
    key.fill(0xAB);
    secure_wipe(key);
    EXPECT(key[0] == 0 && key[15] == 0);
}
