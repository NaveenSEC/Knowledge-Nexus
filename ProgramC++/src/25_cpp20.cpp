// Topic 25 - C++20 (the "big four" + much more)   __cplusplus == 202002L
// ---------------------------------------------------------------------
//   Big four: CONCEPTS (topic 07), RANGES (topic 09), COROUTINES (here), MODULES (import std; build-system dependent)
//   <=> and defaulted ==, designated initialisers, consteval/constinit, using enum
//   std::span, std::format, <bit>, std::jthread + stop_token, std::source_location, char8_t
//   lambdas: template parameter lists []<typename T>(T x), [=, this]; constexpr virtual, constexpr std::vector/string
// Topic 20 covers many of these in depth; this file focuses on what is new in the C++20 STANDARD itself.
#include "topics.hpp"

#include <compare>
#include <concepts>
#include <coroutine>
#include <exception>
#include <span>
#include <version>

namespace {
template <typename T>
struct Generator {                                          // minimal coroutine generator
    struct promise_type {
        T current{};
        Generator get_return_object() { return Generator{std::coroutine_handle<promise_type>::from_promise(*this)}; }
        std::suspend_always initial_suspend() noexcept { return {}; }
        std::suspend_always final_suspend() noexcept { return {}; }
        std::suspend_always yield_value(T v) noexcept { current = v; return {}; }
        void return_void() noexcept {}
        void unhandled_exception() { std::terminate(); }
    };
    explicit Generator(std::coroutine_handle<promise_type> h) : h_(h) {}
    Generator(Generator&& o) noexcept : h_(o.h_) { o.h_ = {}; }
    Generator(const Generator&) = delete;
    ~Generator() { if (h_) h_.destroy(); }
    bool next() { h_.resume(); return !h_.done(); }
    T value() const { return h_.promise().current; }
private:
    std::coroutine_handle<promise_type> h_;
};

Generator<int> can_ids(int first, int count) {              // suspends at every co_yield
    for (int i = 0; i < count; ++i) co_yield first + i;
}

template <std::integral T>
constexpr T half(T v) { return v / 2; }

struct Version { int major, minor; auto operator<=>(const Version&) const = default; };

consteval int compile_time_only(int v) { return v * 3; }
}  // namespace

void topic_25_cpp20() {
    learn::title("25 C++20");
    using learn::sub;

    sub("coroutine generator (co_yield)");
    auto gen = can_ids(0x7E0, 3);
    int collected = 0, last = 0;
    while (gen.next()) { last = gen.value(); ++collected; }
    std::cout << "  generated " << collected << " ids, last 0x" << std::hex << last << std::dec << '\n';
    EXPECT(collected == 3 && last == 0x7E2);

    sub("concepts, <=>, consteval, span, template lambdas");
    EXPECT(half(10) == 5);
    EXPECT((Version{1, 2} < Version{1, 10}));
    constexpr int c = compile_time_only(14);
    int data[]{1, 2, 3, 4};
    std::span<int> s(data);
    auto first_of = []<typename T>(std::span<T> sp) { return sp.front(); };
    EXPECT(c == 42 && s.subspan(1, 2).size() == 2 && first_of(s) == 1);

    sub("feature-test macros (from <version>)");
#ifdef __cpp_lib_jthread
    std::cout << "  std::jthread available\n";
#else
    std::cout << "  std::jthread not in this standard library yet\n";
#endif
#ifdef __cpp_modules
    std::cout << "  modules supported by the compiler\n";
#else
    std::cout << "  modules: not enabled in this build (needs build-system support)\n";
#endif
    std::cout << "  __cplusplus = " << __cplusplus << "L\n";
}
