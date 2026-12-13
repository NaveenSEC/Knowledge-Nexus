// Topic 20 - Modern C++ (C++20, with C++23 notes)
// -----------------------------------------------
//   concepts            readable template constraints           (topic 07)
//   ranges / views      composable lazy pipelines               (topic 09)
//   std::span           non-owning view of contiguous memory: pointer + length, no copy
//   <=>                 three-way comparison                    (topic 05)
//   designated init     Config{.baud = 500000, .fd = true}
//   consteval/constinit compile-time only / static init without "static init order fiasco"
//   std::format         type-safe formatting                    (topic 10)
//   <bit>               std::popcount, std::has_single_bit, std::rotl, std::endian
//   [[likely]], [[nodiscard("reason")]], using enum, std::to_array, contains() on maps
//   C++23 (newer compilers): std::expected, std::print, std::mdspan, deducing this, std::ranges::to
#include "topics.hpp"

#include <array>
#include <bit>
#include <concepts>
#include <map>
#include <numeric>
#include <span>
#include <vector>

namespace {
struct CanConfig {
    int baud = 500000;
    bool fd = false;
    int sample_point_permille = 875;
};

double mean(std::span<const double> values) {                // accepts vector, array, C array
    return values.empty() ? 0.0 : std::accumulate(values.begin(), values.end(), 0.0) / static_cast<double>(values.size());
}

[[nodiscard("check whether the frame was sent")]] bool send_frame(int id) { return id < 0x800; }

template <std::integral T>
constexpr bool is_power_of_two(T x) { return std::has_single_bit(static_cast<std::make_unsigned_t<T>>(x)); }

enum class Color { Red, Green };
std::string color_name(Color c) {
    switch (c) {
        using enum Color;                                     // C++20: no Color:: prefix needed
        case Red: return "red";
        case Green: return "green";
    }
    return "?";
}

constinit int g_boot_count = 0;                              // guaranteed static initialisation
}  // namespace

void topic_20_modern_cpp20() {
    using learn::sub;
    learn::title("20 Modern C++20");

    sub("designated initialisers");
    CanConfig cfg{.baud = 2000000, .fd = true};
    std::cout << "  baud " << cfg.baud << ", fd " << std::boolalpha << cfg.fd << ", sample point " << cfg.sample_point_permille << '\n';
    EXPECT(cfg.fd && cfg.sample_point_permille == 875);

    sub("std::span works with any contiguous container");
    std::vector<double> v{1, 2, 3};
    std::array<double, 2> a{10, 20};
    double raw[] = {4, 6};
    EXPECT(mean(v) == 2.0 && mean(a) == 15.0 && mean(raw) == 5.0);
    std::span<const double> first_two = std::span(v).first(2);
    EXPECT(first_two.size() == 2 && first_two.back() == 2.0);

    sub("<bit> utilities");
    std::cout << "  popcount(0xF0)=" << std::popcount(0xF0u) << " rotl(0x80000001,1)=0x" << std::hex
              << std::rotl(0x80000001u, 1) << std::dec << " little-endian: " << (std::endian::native == std::endian::little) << '\n';
    EXPECT(std::popcount(0xF0u) == 4 && is_power_of_two(64) && !is_power_of_two(96));

    sub("[[nodiscard]], using enum, contains, to_array");
    bool sent = send_frame(0x7E0);
    EXPECT(sent && color_name(Color::Green) == "green");
    std::map<std::string, int> m{{"a", 1}};
    EXPECT(m.contains("a") && !m.contains("b"));
    auto arr = std::to_array({3, 1, 2});
    EXPECT(arr.size() == 3);

    sub("constinit");
    ++g_boot_count;
    EXPECT(g_boot_count >= 1);
}
