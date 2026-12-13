// Topic 06 - Inheritance and polymorphism
// ---------------------------------------
// Concepts:
//   - Base and derived classes: "is-a" relationship (prefer composition "has-a" when in doubt)
//   - public / protected / private inheritance and member access
//   - virtual functions: the call is decided at RUN time by the real object type
//   - override (compiler checks you really override), final (no further overriding)
//   - Pure virtual (= 0) makes an abstract class (an interface)
//   - ALWAYS give a polymorphic base class a virtual destructor
//   - Object slicing: copying a Derived into a Base value loses the Derived part
//   - dynamic_cast for safe down-casting (returns nullptr if wrong type)
//
//   How virtual calls work (typical implementation):
//
//    Circle object            Circle vtable                  Rect vtable
//   +-------------+          +------------------+           +----------------+
//   | vptr -------+--------->| &Circle::area    |           | &Rect::area    |
//   | radius      |          | &Circle::name    |           | &Rect::name    |
//   +-------------+          | &Circle::~Circle |           | &Rect::~Rect   |
//                            +------------------+           +----------------+
//   shape->area()  ==>  (*shape->vptr[0])(shape)
#include "topics.hpp"

#include <memory>
#include <vector>

namespace {
int g_destroyed = 0;

class Shape {                                       // abstract interface
public:
    virtual ~Shape() { ++g_destroyed; }             // virtual destructor!
    virtual double area() const = 0;                // pure virtual
    virtual std::string name() const { return "shape"; }
    std::string describe() const { return name() + " with area " + std::to_string(static_cast<int>(area())); }
};

class Circle : public Shape {
public:
    explicit Circle(double r) : r_(r) {}
    double area() const override { return 3.14159 * r_ * r_; }
    std::string name() const override { return "circle"; }
private:
    double r_;
};

class Rect : public Shape {
public:
    Rect(double w, double h) : w_(w), h_(h) {}
    double area() const override { return w_ * h_; }
    std::string name() const override { return "rect"; }
protected:
    double w_, h_;
};

class Square final : public Rect {                  // final: nobody can derive from Square
public:
    explicit Square(double s) : Rect(s, s) {}
    std::string name() const override { return "square"; }
};

struct Animal { virtual ~Animal() = default; virtual std::string sound() const { return "..."; } };
struct Dog : Animal { std::string sound() const override { return "woof"; } };
}  // namespace

void topic_06_inheritance_polymorphism() {
    using learn::sub;
    learn::title("06 Inheritance and polymorphism");
    g_destroyed = 0;

    sub("one interface, many implementations");
    {
        std::vector<std::unique_ptr<Shape>> shapes;
        shapes.push_back(std::make_unique<Circle>(1.0));
        shapes.push_back(std::make_unique<Rect>(2.0, 3.0));
        shapes.push_back(std::make_unique<Square>(4.0));
        double total = 0;
        for (const auto& s : shapes) {
            std::cout << "  " << s->describe() << '\n';     // virtual dispatch
            total += s->area();
        }
        EXPECT(total > 25.1 && total < 25.2);

        sub("dynamic_cast");
        auto* sq = dynamic_cast<Square*>(shapes[2].get());
        auto* not_sq = dynamic_cast<Square*>(shapes[0].get());
        EXPECT(sq != nullptr && not_sq == nullptr);
    }
    EXPECT(g_destroyed == 3);                                // virtual destructor ran for each

    sub("object slicing");
    Dog d;
    Animal by_value = d;            // sliced: only the Animal part is copied
    const Animal& by_ref = d;       // no slicing through a reference
    std::cout << "  by value: " << by_value.sound() << ", by reference: " << by_ref.sound() << '\n';
    EXPECT(by_value.sound() == "..." && by_ref.sound() == "woof");
}
