// Topic 07 - Templates
// --------------------
// Concepts:
//   - Function templates: one definition, the compiler generates a version per type used
//   - Class templates: containers like std::vector<T>
//   - Template argument deduction, non-type template parameters (std::array<int, 4>)
//   - Full specialisation for a specific type
//   - Variadic templates and fold expressions (C++17): sum(1, 2, 3)
//   - Concepts (C++20): constrain templates with readable requirements
//   - Templates live in headers (the compiler needs the full definition to instantiate)
//
//   template<typename T> T max_of(T a, T b)
//        max_of(3, 7)       --> generates  int    max_of(int, int)
//        max_of(2.5, 1.0)   --> generates  double max_of(double, double)
#include "topics.hpp"

#include <concepts>
#include <vector>

namespace {
template <typename T>
T max_of(T a, T b) { return a > b ? a : b; }

template <typename T, std::size_t N>
class RingBuffer {                                   // fixed capacity, no heap: good for embedded
public:
    bool push(const T& v) {
        if (count_ == N) return false;
        data_[(head_ + count_++) % N] = v;
        return true;
    }
    bool pop(T& out) {
        if (count_ == 0) return false;
        out = data_[head_];
        head_ = (head_ + 1) % N;
        --count_;
        return true;
    }
    std::size_t size() const { return count_; }
    static constexpr std::size_t capacity() { return N; }
private:
    T data_[N]{};
    std::size_t head_ = 0, count_ = 0;
};

template <typename T>
std::string describe(const T&) { return "something"; }
template <>
std::string describe<bool>(const bool& b) { return b ? "yes" : "no"; }   // full specialisation

template <typename... Args>
auto sum(Args... args) { return (args + ... + 0); }                      // fold expression

template <typename... Args>
std::size_t count_args(Args&&...) { return sizeof...(Args); }

template <typename T>
concept Numeric = std::integral<T> || std::floating_point<T>;

template <Numeric T>
T average(const std::vector<T>& v) {
    T total{};
    for (const auto& x : v) total += x;
    return v.empty() ? T{} : total / static_cast<T>(v.size());
}
}  // namespace

void topic_07_templates() {
    using learn::sub;
    learn::title("07 Templates");

    sub("function template");
    std::cout << "  max_of(3,7)=" << max_of(3, 7) << " max_of(2.5,1.0)=" << max_of(2.5, 1.0)
              << " max_of<std::string>=" << max_of<std::string>("pear", "apple") << '\n';
    EXPECT(max_of(3, 7) == 7 && max_of<std::string>("pear", "apple") == "pear");

    sub("class template with a non-type parameter");
    RingBuffer<int, 3> rb;
    rb.push(1); rb.push(2); rb.push(3);
    bool full = !rb.push(4);
    int first = 0;
    rb.pop(first);
    std::cout << "  capacity " << rb.capacity() << ", full rejected: " << std::boolalpha << full
              << ", first out: " << first << '\n';
    EXPECT(full && first == 1 && rb.size() == 2);

    sub("specialisation");
    EXPECT(describe(true) == "yes" && describe(5) == "something");

    sub("variadic templates and folds");
    std::cout << "  sum(1,2,3,4)=" << sum(1, 2, 3, 4) << " count_args=" << count_args(1, "a", 2.0) << '\n';
    EXPECT(sum(1, 2, 3, 4) == 10 && count_args(1, "a", 2.0) == 3);

    sub("concepts");
    std::cout << "  average({2,4,9}) = " << average(std::vector<int>{2, 4, 9}) << '\n';
    EXPECT(average(std::vector<double>{1.0, 2.0}) == 1.5);
    // average(std::vector<std::string>{}) would not compile: "constraints not satisfied: Numeric"
}
