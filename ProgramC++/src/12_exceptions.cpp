// Topic 12 - Exceptions and exception safety
// ------------------------------------------
// Concepts:
//   - throw / try / catch; catch by const reference; most-derived catch first
//   - Standard hierarchy:  std::exception
//                            +-- std::logic_error   (invalid_argument, out_of_range, ...)
//                            +-- std::runtime_error (overflow_error, system_error, ...)
//                            +-- std::bad_alloc, std::bad_cast ...
//   - Stack unwinding: destructors of local objects run while the exception travels up -> RAII cleans up
//   - noexcept: promise "this never throws" (move constructors, destructors, swap)
//   - Exception-safety guarantees: no-throw > strong (all-or-nothing) > basic (valid state) > none
//   - Don't use exceptions for normal control flow; in hard real-time/embedded code they are
//     often disabled (-fno-exceptions) and error codes / std::optional / std::expected are used
#include "topics.hpp"

#include <stdexcept>
#include <vector>

namespace {
class SensorError : public std::runtime_error {
public:
    SensorError(const std::string& what, int code) : std::runtime_error(what), code_(code) {}
    int code() const noexcept { return code_; }
private:
    int code_;
};

std::vector<std::string> g_trace;
struct Guard {
    std::string name;
    explicit Guard(std::string n) : name(std::move(n)) { g_trace.push_back("acquire " + name); }
    ~Guard() { g_trace.push_back("release " + name); }
};

double read_sensor(int id) {
    Guard g("bus");
    if (id < 0) throw std::invalid_argument("negative sensor id");
    if (id == 13) throw SensorError("sensor 13 not responding", 0x13);
    return 20.0 + id;
}

class Inventory {                                    // strong guarantee: all-or-nothing
public:
    void add_all(const std::vector<int>& items) {
        std::vector<int> copy = items_;              // work on a copy
        for (int i : items) {
            if (i < 0) throw std::invalid_argument("negative item");
            copy.push_back(i);
        }
        items_.swap(copy);                           // commit with a no-throw swap
    }
    std::size_t size() const noexcept { return items_.size(); }
private:
    std::vector<int> items_;
};
}  // namespace

void topic_12_exceptions() {
    using learn::sub;
    learn::title("12 Exceptions");
    g_trace.clear();

    sub("catching specific and general exceptions");
    int caught_code = 0;
    for (int id : {5, -1, 13}) {
        try {
            std::cout << "  sensor " << id << " = " << read_sensor(id) << '\n';
        } catch (const SensorError& e) {             // most specific first
            caught_code = e.code();
            std::cout << "  SensorError: " << e.what() << " (code 0x" << std::hex << e.code() << std::dec << ")\n";
        } catch (const std::exception& e) {
            std::cout << "  std::exception: " << e.what() << '\n';
        }
    }
    EXPECT(caught_code == 0x13);

    sub("stack unwinding releases resources (RAII)");
    std::cout << "  trace:";
    for (const auto& t : g_trace) std::cout << " [" << t << ']';
    std::cout << '\n';
    EXPECT(g_trace.size() == 6 && g_trace.back() == "release bus");

    sub("strong guarantee");
    Inventory inv;
    inv.add_all({1, 2});
    try { inv.add_all({3, -4, 5}); } catch (const std::invalid_argument&) {}
    std::cout << "  inventory size after failed add: " << inv.size() << " (unchanged)\n";
    EXPECT(inv.size() == 2);

    sub("noexcept");
    EXPECT(noexcept(inv.size()));
    EXPECT(!noexcept(read_sensor(1)));
}
