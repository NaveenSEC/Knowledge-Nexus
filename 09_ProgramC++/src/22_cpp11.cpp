// Topic 22 - C++11 ("modern C++" begins)          __cplusplus == 201103L
// --------------------------------------------------------------------
//   auto, decltype, range-for, nullptr, enum class, static_assert
//   lambdas, std::function, move semantics (&&, std::move), perfect forwarding
//   brace/uniform initialisation, initializer_list, delegating constructors, = default / = delete
//   override / final, constexpr (single-return functions), variadic templates, using aliases
//   unique_ptr / shared_ptr / weak_ptr, std::array, unordered_map, <thread> <mutex> <atomic> <chrono> <random>
//   raw string literals R"(...)", user-defined literals, noexcept, long long, char16_t/char32_t
// This file is valid C++11: g++ -std=c++11 -DSTANDALONE_TOPIC=topic_22_cpp11 ...
#include "topics.hpp"

#include <array>
#include <atomic>
#include <memory>
#include <thread>
#include <unordered_map>
#include <vector>

namespace {
enum class Mode : unsigned char { Off, On };
constexpr int square(int x) { return x * x; }               // C++11 constexpr: one return statement
static_assert(square(4) == 16, "evaluated by the compiler");

template <typename T> using Vec = std::vector<T>;           // alias template

template <typename T> T sum_all(T v) { return v; }
template <typename T, typename... Rest> T sum_all(T first, Rest... rest) { return first + sum_all(rest...); }   // recursion: C++17 folds are simpler

constexpr unsigned long long operator""_kbit(unsigned long long v) { return v * 1000ULL; }   // user-defined literal

struct Widget {
    Widget() : Widget(42) {}                                // delegating constructor
    explicit Widget(int v) : value(v) {}
    Widget(const Widget&) = delete;                         // non-copyable
    Widget(Widget&&) noexcept = default;
    int value;
};
}  // namespace

void topic_22_cpp11() {
    learn::title("22 C++11");
    using learn::sub;

    sub("auto, decltype, range-for, nullptr, enum class");
    auto x = 5;
    decltype(x) y = x * 2;
    int* p = nullptr;
    Mode m = Mode::On;
    Vec<int> v{1, 2, 3};
    int total = 0;
    for (auto n : v) total += n;
    EXPECT(y == 10 && p == nullptr && m == Mode::On && total == 6);

    sub("lambdas, smart pointers, move-only types");
    auto add = [](int a, int b) { return a + b; };
    std::unique_ptr<Widget> w(new Widget());                // make_unique arrives in C++14
    auto s = std::make_shared<int>(7);
    Widget moved = std::move(*w);
    EXPECT(add(2, 3) == 5 && moved.value == 42 && *s == 7);

    sub("variadic templates, user-defined literals, raw strings");
    EXPECT(sum_all(1, 2, 3, 4) == 10);
    EXPECT(500_kbit == 500000ULL);
    const char* path = R"(C:\Workspace\Knowledge-Nexus)";  // no escaping needed
    std::cout << "  raw string: " << path << '\n';

    sub("std::array, unordered_map, threads and atomics");
    std::array<int, 3> arr{{4, 5, 6}};
    std::unordered_map<std::string, int> ids{{"ECM", 0x7E0}};
    std::atomic<int> hits(0);
    std::thread t([&hits] { for (int i = 0; i < 1000; ++i) ++hits; });
    t.join();
    EXPECT(arr.size() == 3 && ids["ECM"] == 0x7E0 && hits == 1000);
    std::cout << "  __cplusplus = " << __cplusplus << "L\n";
}
