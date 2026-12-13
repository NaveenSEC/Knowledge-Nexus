// Topic 24 - C++17                                __cplusplus == 201703L
// ------------------------------------------------
//   structured bindings  auto [k, v] = pair;       if / switch with initialiser
//   if constexpr, fold expressions, class template argument deduction (CTAD): std::pair p{1, 2.0}
//   inline variables, nested namespaces a::b::c, [[nodiscard]] [[maybe_unused]] [[fallthrough]]
//   guaranteed copy elision, constexpr lambdas, __has_include
//   std::optional, std::variant, std::any, std::string_view, std::filesystem, std::byte
//   parallel algorithms (std::execution::par), std::clamp, std::gcd/lcm, std::size
#include "topics.hpp"

#include <algorithm>
#include <cstddef>
#include <map>
#include <numeric>
#include <optional>
#include <string_view>
#include <tuple>
#include <variant>
#include <vector>

namespace kn::cpp17::demo {                                // nested namespace definition
inline constexpr int kMaxEcus = 32;                         // inline variable (one definition everywhere)
}

namespace {
template <typename... T> auto sum17(T... v) { return (v + ...); }          // fold expression

template <typename T> std::string describe(const T& v) {
    if constexpr (std::is_integral_v<T>) return "integer " + std::to_string(v);
    else if constexpr (std::is_floating_point_v<T>) return "floating";
    else return "other";
}

[[nodiscard]] std::optional<int> parse_id(std::string_view s) {
    if (s.size() > 2 && s.substr(0, 2) == "0x") return std::stoi(std::string(s.substr(2)), nullptr, 16);
    return std::nullopt;
}
}  // namespace

void topic_24_cpp17() {
    learn::title("24 C++17");
    using learn::sub;

    sub("structured bindings and if-with-initialiser");
    std::map<std::string, int> ids{{"ECM", 0x7E0}, {"TCU", 0x7E1}};
    int count = 0;
    for (const auto& [name, id] : ids) { (void)name; count += id > 0; }
    if (auto it = ids.find("TCU"); it != ids.end()) EXPECT(it->second == 0x7E1);
    EXPECT(count == 2);

    sub("CTAD, fold expressions, if constexpr");
    std::pair p{1, 2.5};                                   // std::pair<int, double> deduced
    std::vector v{1, 2, 3};                                 // std::vector<int>
    EXPECT(p.second == 2.5 && v.size() == 3 && sum17(1, 2, 3, 4) == 10);
    EXPECT(describe(5) == "integer 5" && describe(1.0) == "floating");

    sub("optional, variant, string_view, std::byte");
    EXPECT(parse_id("0x7E0").value_or(-1) == 0x7E0 && !parse_id("ECM"));
    std::variant<int, std::string> cfg = std::string("auto");
    EXPECT(std::holds_alternative<std::string>(cfg));
    std::byte b{0x0F};
    b <<= 4;
    EXPECT(std::to_integer<int>(b) == 0xF0);

    sub("small library helpers");
    EXPECT(std::clamp(150, 0, 100) == 100 && std::gcd(12, 18) == 6 && std::size(ids) == 2);
    EXPECT(kn::cpp17::demo::kMaxEcus == 32);
    std::cout << "  __cplusplus = " << __cplusplus << "L\n";
}
