// Topic 18 - Design patterns in modern C++
// ----------------------------------------
//   Pattern     Idea                                         C++ tool used here
//   ---------   ------------------------------------------   -------------------------------
//   RAII        tie resource lifetime to an object           destructor (topic 11)
//   Singleton   exactly one instance (use sparingly!)        function-local static (thread-safe)
//   Factory     create objects without naming the class      std::unique_ptr<Base> + map of creators
//   Observer    notify subscribers when something changes    std::function callbacks
//   Strategy    swap an algorithm at run time                std::function / interface
//   CRTP        static polymorphism, no virtual calls        template <class Derived> class Base
//   State       object behaviour depends on its state         std::variant of state structs
//
//   Observer:   Sensor --notify(value)--> [ logger, dashboard, alarm ]
#include "topics.hpp"

#include <functional>
#include <map>
#include <memory>
#include <vector>

namespace {
class Config {                                       // Singleton (Meyers)
public:
    static Config& instance() {
        static Config c;                             // created once, thread-safe since C++11
        return c;
    }
    int baud = 500000;
private:
    Config() = default;
};

struct Transport { virtual ~Transport() = default; virtual std::string name() const = 0; };
struct CanBus : Transport { std::string name() const override { return "CAN"; } };
struct Ethernet : Transport { std::string name() const override { return "Ethernet"; } };

std::unique_ptr<Transport> make_transport(const std::string& kind) {   // Factory
    static const std::map<std::string, std::function<std::unique_ptr<Transport>()>> creators{
        {"can", [] { return std::make_unique<CanBus>(); }},
        {"eth", [] { return std::make_unique<Ethernet>(); }},
    };
    auto it = creators.find(kind);
    return it == creators.end() ? nullptr : it->second();
}

class Sensor {                                       // Observer
public:
    using Callback = std::function<void(double)>;
    void subscribe(Callback cb) { subs_.push_back(std::move(cb)); }
    void update(double v) { for (auto& s : subs_) s(v); }
private:
    std::vector<Callback> subs_;
};

class Compressor {                                   // Strategy
public:
    using Algorithm = std::function<std::string(const std::string&)>;
    explicit Compressor(Algorithm a) : algo_(std::move(a)) {}
    void set(Algorithm a) { algo_ = std::move(a); }
    std::string run(const std::string& s) const { return algo_(s); }
private:
    Algorithm algo_;
};

std::string run_length(const std::string& s) {
    std::string out;
    for (std::size_t i = 0; i < s.size();) {
        std::size_t j = i;
        while (j < s.size() && s[j] == s[i]) ++j;
        out += std::to_string(j - i) + s[i];
        i = j;
    }
    return out;
}

template <typename Derived>
struct Shape {                                       // CRTP: no vtable, call resolved at compile time
    double area() const { return static_cast<const Derived*>(this)->area_impl(); }
};
struct Sq : Shape<Sq> { double s; explicit Sq(double v) : s(v) {} double area_impl() const { return s * s; } };
}  // namespace

void topic_18_design_patterns() {
    using learn::sub;
    learn::title("18 Design patterns");

    sub("singleton");
    Config::instance().baud = 250000;
    EXPECT(&Config::instance() == &Config::instance() && Config::instance().baud == 250000);

    sub("factory");
    auto t = make_transport("eth");
    std::cout << "  created " << t->name() << '\n';
    EXPECT(t && t->name() == "Ethernet" && !make_transport("wifi"));

    sub("observer");
    Sensor temp;
    std::vector<std::string> events;
    temp.subscribe([&](double v) { events.push_back("log " + std::to_string(static_cast<int>(v))); });
    temp.subscribe([&](double v) { if (v > 90) events.push_back("ALARM"); });
    temp.update(25);
    temp.update(95);
    for (const auto& e : events) std::cout << "  " << e << '\n';
    EXPECT(events.size() == 3 && events.back() == "ALARM");

    sub("strategy");
    Compressor c(run_length);
    std::string a = c.run("aaabcc");
    c.set([](const std::string& s) { return s; });   // swap to "no compression"
    std::cout << "  run-length: " << a << ", identity: " << c.run("aaabcc") << '\n';
    EXPECT(a == "3a1b2c");

    sub("CRTP");
    EXPECT(Sq{3}.area() == 9.0);
}
