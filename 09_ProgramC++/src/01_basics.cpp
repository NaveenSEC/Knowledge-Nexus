// Topic 01 - C++ basics
// ---------------------
// Concepts:
//   - iostream: std::cout << ..., std::cin >> ..., std::getline
//   - namespaces: std::, your own namespace, 'using' declarations (avoid 'using namespace std' in headers)
//   - references (int& r = x): an alias, must be bound, cannot be re-seated, never null
//   - const references (const T&): pass big objects without copying
//   - auto: type deduced from the initialiser
//   - uniform / brace initialisation: int x{5}; prevents narrowing (int y{3.7} is an error)
//   - range-based for: for (auto& x : container)
//   - std::string instead of char arrays
//
//   C vs C++ in one line:   C: printf("%d\n", x);     C++: std::cout << x << '\n';
#include "topics.hpp"

#include <vector>

namespace shop {
constexpr double kTax = 0.18;
double with_tax(double price) { return price * (1.0 + kTax); }
}  // namespace shop

static void add_bonus(int& salary) { salary += 1000; }               // modifies the caller's variable
static std::size_t length(const std::string& s) { return s.size(); } // no copy, read-only

void topic_01_basics() {
    using learn::sub;
    learn::title("01 Basics");

    sub("output with iostream");
    int age = 30;
    double pi = 3.14159;
    std::cout << "  age = " << age << ", pi = " << pi << ", bool = " << std::boolalpha << true << '\n';

    sub("namespaces");
    std::cout << "  shop::with_tax(100) = " << shop::with_tax(100.0) << '\n';
    EXPECT(shop::with_tax(100.0) > 117.9 && shop::with_tax(100.0) < 118.1);

    sub("references");
    int salary = 5000;
    int& ref = salary;          // ref IS salary
    ref += 1;
    add_bonus(salary);
    std::cout << "  salary = " << salary << " (changed through a reference)\n";
    EXPECT(salary == 6001);
    EXPECT(&ref == &salary);

    sub("auto and brace initialisation");
    auto count = 10;            // int
    auto ratio = 0.5;           // double
    auto name = std::string{"Naveen"};
    int safe{42};               // int bad{4.2}; would not compile (narrowing)
    std::cout << "  count " << count << ", ratio " << ratio << ", name " << name << ", safe " << safe << '\n';
    EXPECT(length(name) == 6);

    sub("range-based for over a vector");
    std::vector<int> v{1, 2, 3, 4};
    int sum = 0;
    for (int x : v) sum += x;          // copy of each element
    for (int& x : v) x *= 10;          // reference: modifies the elements
    std::cout << "  sum = " << sum << ", v[3] after *10 = " << v[3] << '\n';
    EXPECT(sum == 10 && v[3] == 40);

    sub("std::string is a real type");
    std::string greeting = "Hello";
    greeting += ", " + name + "!";
    std::cout << "  " << greeting << " (" << greeting.size() << " chars)\n";
    EXPECT(greeting == "Hello, Naveen!");
}
