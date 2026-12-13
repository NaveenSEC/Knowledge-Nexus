// Topic 02 - Functions, overloading, lambdas
// ------------------------------------------
// Concepts:
//   - Function overloading: same name, different parameter types (resolved at compile time)
//   - Default arguments
//   - inline and constexpr functions (constexpr can run at compile time)
//   - Lambdas: [capture](params) -> ret { body }
//        [=] copy everything used   [&] reference everything used
//        [x, &y] explicit            [this] the current object
//        mutable lambdas, generic lambdas (auto params)
//   - std::function: type-erased callable (stores any lambda/function with that signature)
//   - Function pointers still work (C style)
//
//   A lambda is an object of an unnamed class with operator():
//       auto f = [k](int x) { return x * k; };   ~   struct _ { int k; int operator()(int x) const { return x*k; } };
#include "topics.hpp"

#include <algorithm>
#include <functional>
#include <vector>

static int area(int side) { return side * side; }
static int area(int w, int h) { return w * h; }
static double area(double r) { return 3.14159 * r * r; }

static std::string greet(const std::string& name, const std::string& greeting = "Hello") {
    return greeting + ", " + name;
}

constexpr int factorial(int n) { return n <= 1 ? 1 : n * factorial(n - 1); }
static_assert(factorial(5) == 120, "computed by the compiler");

static int apply_twice(const std::function<int(int)>& f, int x) { return f(f(x)); }

void topic_02_functions_lambdas() {
    using learn::sub;
    learn::title("02 Functions and lambdas");

    sub("overloading");
    std::cout << "  area(3)=" << area(3) << " area(2,5)=" << area(2, 5) << " area(1.0)=" << area(1.0) << '\n';
    EXPECT(area(3) == 9 && area(2, 5) == 10);

    sub("default arguments");
    std::cout << "  " << greet("Asha") << " / " << greet("Ravi", "Vanakkam") << '\n';
    EXPECT(greet("A") == "Hello, A");

    sub("constexpr: evaluated at compile time");
    constexpr int f10 = factorial(10);
    std::cout << "  10! = " << f10 << '\n';

    sub("lambdas and captures");
    int k = 3;
    auto times_k = [k](int x) { return x * k; };       // copy of k
    auto add_to_k = [&k](int x) { k += x; };            // reference to k
    add_to_k(2);
    std::cout << "  times_k(10)=" << times_k(10) << " (captured k=3 by value), k is now " << k << '\n';
    EXPECT(times_k(10) == 30 && k == 5);

    auto counter = [n = 0]() mutable { return ++n; };   // init-capture + mutable state
    counter(); counter();
    EXPECT(counter() == 3);

    auto generic_max = [](auto a, auto b) { return a > b ? a : b; };   // works for any comparable type
    EXPECT(generic_max(3, 7) == 7 && generic_max(std::string("b"), std::string("a")) == "b");

    sub("lambdas with algorithms");
    std::vector<int> v{5, 12, 7, 20, 3};
    auto big = std::count_if(v.begin(), v.end(), [](int x) { return x > 6; });
    std::sort(v.begin(), v.end(), [](int a, int b) { return a > b; });   // descending
    std::cout << "  values > 6: " << big << ", largest after sort: " << v.front() << '\n';
    EXPECT(big == 3 && v.front() == 20);

    sub("std::function holds any callable");
    std::function<int(int)> op = times_k;
    std::cout << "  apply_twice(times_k, 2) = " << apply_twice(op, 2) << '\n';
    EXPECT(apply_twice([](int x) { return x + 1; }, 0) == 2);
}
