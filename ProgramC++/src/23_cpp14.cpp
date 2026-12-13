// Topic 23 - C++14 (polishing C++11)              __cplusplus == 201402L
// --------------------------------------------------------------------
//   generic lambdas (auto parameters), init-capture [p = std::move(ptr)]
//   relaxed constexpr (loops, if, local variables), return type deduction for functions
//   std::make_unique, binary literals 0b1010, digit separators 1'000'000
//   variable templates, [[deprecated]], std::exchange, std::integer_sequence, heterogeneous lookup
//   C++14 is the base of AUTOSAR C++14 coding guidelines (see Coding-Rules/)
#include "topics.hpp"

#include <map>
#include <memory>
#include <utility>

namespace {
constexpr int popcount14(unsigned v) {                     // loops allowed in C++14 constexpr
    int c = 0;
    while (v) { v &= v - 1; ++c; }
    return c;
}
static_assert(popcount14(0xF0F0u) == 8, "relaxed constexpr");

template <typename T> constexpr T pi = T(3.1415926535897932385L);   // variable template

auto make_pair_sum(int a, int b) { return a + b; }        // return type deduced

}  // namespace

namespace legacy {
[[deprecated("use make_pair_sum")]] int old_sum(int a, int b) { return a + b; }   // calling it gives a warning
}  // namespace legacy

void topic_23_cpp14() {
    learn::title("23 C++14");
    using learn::sub;

    sub("generic lambda and init-capture");
    auto twice = [](auto v) { return v + v; };
    auto owner = std::make_unique<std::string>("moved into the lambda");
    auto keep = [s = std::move(owner)] { return s->size(); };
    EXPECT(twice(21) == 42 && twice(std::string("ab")) == "abab");
    EXPECT(keep() == 21 && owner == nullptr);

    sub("binary literals, digit separators, variable templates");
    unsigned mask = 0b1010'0101;
    long rpm_limit = 6'500;
    std::cout << "  0b1010'0101 = " << mask << ", pi<float> = " << pi<float> << '\n';
    EXPECT(mask == 0xA5u && rpm_limit == 6500 && pi<double> > 3.14);

    sub("relaxed constexpr, deduced return, std::exchange");
    constexpr int bits = popcount14(0xFFu);
    int state = 1;
    int previous = std::exchange(state, 2);
    EXPECT(bits == 8 && make_pair_sum(2, 3) == 5 && previous == 1 && state == 2);

    sub("heterogeneous lookup with std::less<>");
    std::map<std::string, int, std::less<>> m{{"ECM", 1}};
    EXPECT(m.find("ECM") != m.end());                      // no temporary std::string created
    std::cout << "  __cplusplus = " << __cplusplus << "L\n";
}
