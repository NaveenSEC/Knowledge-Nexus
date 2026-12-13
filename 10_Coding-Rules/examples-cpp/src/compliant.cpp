// compliant.cpp - each block is the COMPLIANT form of a rule broken in analysis/noncompliant.cpp.
#include "rules.hpp"

#include <array>
#include <cstdint>
#include <limits>
#include <memory>
#include <optional>
#include <random>
#include <stdexcept>
#include <utility>
#include <vector>

namespace rules {
namespace {
int g_destroyed = 0;

class Base {
public:
    Base() = default;
    virtual ~Base() = default;                   // CERT OOP52-CPP: virtual destructor
    Base(const Base&) = delete;                  // rule of five made explicit (AUTOSAR A12-0-1 theme)
    Base& operator=(const Base&) = delete;
    Base(Base&&) = delete;
    Base& operator=(Base&&) = delete;
    virtual int run() const = 0;
};

class Derived final : public Base {
public:
    ~Derived() override { ++g_destroyed; }
    int run() const override { return 42; }      // 'override' always written
};

class Sensor {
public:
    static std::unique_ptr<Sensor> create() {    // CERT OOP50-CPP: no virtual call in the constructor;
        auto s = std::make_unique<Sensor>();     // two-phase init through a factory instead
        s->init();
        return s;
    }
    void init() { ready_ = true; }
    bool ready() const { return ready_; }
private:
    bool ready_ = false;
};

class Buffer {                                   // CERT OOP54-CPP: self-assignment safe (copy-and-swap)
public:
    Buffer() = default;
    Buffer(const Buffer&) = default;
    Buffer(Buffer&&) noexcept = default;
    Buffer& operator=(Buffer other) noexcept { data_.swap(other.data_); return *this; }
    ~Buffer() = default;
    std::array<int, 4>& data() { return data_; }
private:
    std::array<int, 4> data_{};
};

template <typename... Ts>
constexpr int sum_values(Ts... v) { return (0 + ... + v); }   // CERT DCL50-CPP: variadic template, not "..."

std::optional<double> ratio(std::int32_t a, std::int32_t b) {
    if (b == 0) { return std::nullopt; }
    return static_cast<double>(a) / static_cast<double>(b);    // named cast, no C-style cast
}

class ConfigError : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

std::uint16_t parse_port(const std::string& s) {
    const unsigned long v = std::stoul(s);
    if (v > std::numeric_limits<std::uint16_t>::max()) { throw ConfigError("port out of range"); }
    return static_cast<std::uint16_t>(v);
}
}  // namespace

void demo_classes_and_lifetime() {
    std::cout << "\n-- classes and lifetime --\n";
    {
        std::unique_ptr<Base> b = std::make_unique<Derived>();
        check(b->run() == 42, "CERT OOP52-CPP", "polymorphic delete through base is safe");
    }
    check(g_destroyed == 1, "CERT OOP52-CPP", "derived destructor ran");
    check(Sensor::create()->ready(), "CERT OOP50-CPP", "no virtual call during construction");
    Buffer a;
    a.data()[0] = 7;
    Buffer& alias = a;
    a = alias;                                    // self-assignment
    check(a.data()[0] == 7, "CERT OOP54-CPP", "self-assignment keeps data");
}

void demo_memory_and_ownership() {
    std::cout << "\n-- memory and ownership --\n";
    auto arr = std::make_unique<int[]>(10);      // CERT MEM51-CPP: correct delete[] automatically
    arr[9] = 1;
    check(arr[9] == 1, "CERT MEM51-CPP", "array owned by unique_ptr<int[]>");
    std::vector<int> v(10, 0);                    // or simply a container (MISRA/AUTOSAR: no raw new/delete)
    check(v.size() == 10U, "MISRA C++ / AUTOSAR", "RAII containers instead of new/delete");
}

void demo_types_and_casts() {
    std::cout << "\n-- types and casts --\n";
    check(sum_values(1, 2, 3) == 6, "CERT DCL50-CPP", "type-safe variadic template");
    check(ratio(1, 4).value_or(0.0) == 0.25, "MISRA C++ casts", "static_cast, division by zero handled");
    check(!ratio(1, 0).has_value(), "CERT INT/FLP", "zero divisor rejected");
    const std::int32_t big = 70000;
    check(big > std::numeric_limits<std::int16_t>::max(), "no narrowing", "range checked before conversion");
}

void demo_errors_and_exceptions() {
    std::cout << "\n-- errors and exceptions --\n";
    bool caught = false;
    try {
        (void)parse_port("70000");
    } catch (const ConfigError& e) {              // CERT ERR61-CPP: catch by (const) reference
        caught = std::string(e.what()) == "port out of range";
    }
    check(caught, "CERT ERR61-CPP", "exception derived from std::exception, caught by reference");
    check(parse_port("13400") == 13400U, "CERT ERR62-CPP", "string converted with checks");
}

void demo_containers_and_randomness() {
    std::cout << "\n-- containers and randomness --\n";
    const std::vector<int> v{1, 2, 3};
    bool threw = false;
    try { (void)v.at(v.size()); } catch (const std::out_of_range&) { threw = true; }
    check(threw, "CERT CTR50-CPP", "bounds-checked access");
    std::random_device rd;                         // CERT MSC50/51-CPP: seeded engine, not std::rand
    std::mt19937 gen(rd());
    std::uniform_int_distribution<int> dist(1, 6);
    const int roll = dist(gen);
    check(roll >= 1 && roll <= 6, "CERT MSC50-CPP", "<random> engine and distribution");
}
}  // namespace rules
