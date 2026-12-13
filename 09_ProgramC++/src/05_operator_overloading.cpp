// Topic 05 - Operator overloading
// -------------------------------
// Concepts:
//   - Give user types natural syntax: a + b, a == b, std::cout << a, v[i], f(x)
//   - Member vs free (non-member) operators; free functions allow symmetric conversions
//   - Implement += first, then + in terms of +=
//   - C++20 three-way comparison: auto operator<=>(const T&) const = default;
//     generates <, <=, >, >= (and == when defaulted)
//   - Don't surprise users: + should add, == should compare
#include "topics.hpp"

#include <compare>
#include <sstream>
#include <set>
#include <vector>

namespace {
struct Vec2 {
    double x{}, y{};

    Vec2& operator+=(const Vec2& o) { x += o.x; y += o.y; return *this; }
    Vec2 operator-() const { return {-x, -y}; }
    friend Vec2 operator+(Vec2 a, const Vec2& b) { return a += b; }
    friend Vec2 operator*(double k, const Vec2& v) { return {k * v.x, k * v.y}; }
    bool operator==(const Vec2&) const = default;
    friend std::ostream& operator<<(std::ostream& os, const Vec2& v) { return os << '(' << v.x << ", " << v.y << ')'; }
};

struct Version {                                   // compares major, then minor, then patch
    int major, minor, patch;
    auto operator<=>(const Version&) const = default;
};

class Polynomial {                                 // operator() and operator[]
public:
    explicit Polynomial(std::initializer_list<double> c) : c_(c) {}
    double operator()(double x) const {            // Horner's method
        double r = 0;
        for (auto it = c_.rbegin(); it != c_.rend(); ++it) r = r * x + *it;
        return r;
    }
    double operator[](std::size_t i) const { return c_.at(i); }
private:
    std::vector<double> c_;
};
}  // namespace

void topic_05_operator_overloading() {
    using learn::sub;
    learn::title("05 Operator overloading");

    sub("arithmetic and stream output");
    Vec2 a{1, 2}, b{3, 4};
    Vec2 c = a + b;
    std::ostringstream out;
    out << c << ' ' << -a << ' ' << 2.0 * b;
    std::cout << "  " << out.str() << '\n';
    EXPECT(c == (Vec2{4, 6}));
    EXPECT(out.str() == "(4, 6) (-1, -2) (6, 8)");

    sub("spaceship operator <=>");
    Version v1{1, 4, 2}, v2{1, 10, 0};
    std::cout << "  1.4.2 < 1.10.0 ? " << std::boolalpha << (v1 < v2) << '\n';
    EXPECT(v1 < v2 && v2 > v1 && v1 != v2);
    std::set<Version> versions{{2, 0, 0}, {1, 0, 0}, {1, 5, 0}};
    EXPECT(versions.begin()->major == 1 && versions.rbegin()->major == 2);   // set sorts with <

    sub("call operator and subscript");
    Polynomial p{1, 0, 2};          // 1 + 0x + 2x^2
    std::cout << "  p(3) = " << p(3) << ", coefficient[2] = " << p[2] << '\n';
    EXPECT(p(3) == 19.0);
}
