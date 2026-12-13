// Topic 14 - Vocabulary types: optional, variant, any, tuple, pair, structured bindings
// -------------------------------------------------------------------------------------
//   std::optional<T>      "a T or nothing"       - replaces magic values like -1 or nullptr
//   std::variant<A,B,C>   "exactly one of A/B/C" - a type-safe tagged union (see C topic 09)
//   std::visit            call the right lambda for whichever type the variant holds
//   std::any              any copyable type (rarely needed)
//   std::pair / tuple     group values; structured bindings unpack them: auto [a, b] = ...
#include "topics.hpp"

#include <any>
#include <map>
#include <optional>
#include <tuple>
#include <variant>
#include <vector>

namespace {
std::optional<int> find_can_id(const std::map<std::string, int>& table, const std::string& ecu) {
    if (auto it = table.find(ecu); it != table.end()) return it->second;
    return std::nullopt;
}

struct Ok { double value; };
struct Timeout { int ms; };
struct Fault { std::string reason; };
using Reading = std::variant<Ok, Timeout, Fault>;

template <class... Ts> struct overloaded : Ts... { using Ts::operator()...; };   // classic helper
template <class... Ts> overloaded(Ts...) -> overloaded<Ts...>;

std::string describe(const Reading& r) {
    return std::visit(overloaded{
        [](const Ok& o) { return "ok " + std::to_string(static_cast<int>(o.value)); },
        [](const Timeout& t) { return "timeout after " + std::to_string(t.ms) + " ms"; },
        [](const Fault& f) { return "fault: " + f.reason; },
    }, r);
}

std::tuple<int, int, double> stats(const std::vector<int>& v) {
    int mn = v.front(), mx = v.front();
    double sum = 0;
    for (int x : v) { mn = std::min(mn, x); mx = std::max(mx, x); sum += x; }
    return {mn, mx, sum / static_cast<double>(v.size())};
}
}  // namespace

void topic_14_vocabulary_types() {
    using learn::sub;
    learn::title("14 optional, variant, any, tuple");

    sub("optional");
    std::map<std::string, int> table{{"ECM", 0x7E0}};
    auto hit = find_can_id(table, "ECM");
    auto miss = find_can_id(table, "XYZ");
    std::cout << "  ECM -> " << (hit ? std::to_string(*hit) : "none") << ", XYZ -> " << miss.value_or(-1) << '\n';
    EXPECT(hit.has_value() && *hit == 0x7E0 && !miss);

    sub("variant + visit");
    std::vector<Reading> readings{Ok{21.5}, Timeout{50}, Fault{"short to ground"}};
    for (const auto& r : readings) std::cout << "  " << describe(r) << '\n';
    EXPECT(std::holds_alternative<Timeout>(readings[1]));
    EXPECT(describe(readings[2]) == "fault: short to ground");

    sub("any");
    std::any box = 42;
    box = std::string("now a string");
    EXPECT(box.type() == typeid(std::string) && std::any_cast<std::string>(box) == "now a string");

    sub("tuple and structured bindings");
    auto [mn, mx, avg] = stats({4, 8, 15, 16, 23, 42});
    std::cout << "  min " << mn << " max " << mx << " avg " << avg << '\n';
    EXPECT(mn == 4 && mx == 42 && avg == 18.0);
    std::pair<std::string, int> p{"rpm", 3000};
    auto& [key, val] = p;
    val += 500;
    EXPECT(p.second == 3500 && key == "rpm");
}
