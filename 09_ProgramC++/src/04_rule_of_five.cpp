// Topic 04 - Rule of 0 / 3 / 5: copying and moving resources
// ----------------------------------------------------------
// If a class owns a raw resource (heap memory, file, socket), the compiler-generated
// copy would copy the POINTER, and two objects would free the same memory.
//
//   Rule of 3: if you write one of destructor / copy constructor / copy assignment, write all three.
//   Rule of 5: add move constructor and move assignment (cheap transfer of ownership).
//   Rule of 0: better - own resources through std::vector, std::string, std::unique_ptr,
//              and write none of the five.
//
//   Shallow copy (BUG)            Deep copy                     Move
//   a.data --+                    a.data --> [1 2 3]            a.data --> nullptr
//            +--> [1 2 3]         b.data --> [1 2 3] (new)      b.data --> [1 2 3] (stolen)
//   b.data --+
#include "topics.hpp"

#include <algorithm>
#include <cstring>
#include <utility>
#include <vector>

namespace {
struct Counters {
    int copies = 0, moves = 0;
} g_count;

class Buffer {                           // "rule of 5" by hand, to see what happens
public:
    explicit Buffer(std::size_t n) : size_(n), data_(new int[n]{}) {}
    ~Buffer() { delete[] data_; }

    Buffer(const Buffer& other) : size_(other.size_), data_(new int[other.size_]) {          // copy ctor
        std::copy(other.data_, other.data_ + size_, data_);
        ++g_count.copies;
    }
    Buffer& operator=(const Buffer& other) {                                                  // copy assign
        if (this != &other) {
            Buffer tmp(other);           // copy-and-swap: strong exception safety
            swap(tmp);
        }
        return *this;
    }
    Buffer(Buffer&& other) noexcept : size_(other.size_), data_(other.data_) {               // move ctor
        other.size_ = 0;
        other.data_ = nullptr;
        ++g_count.moves;
    }
    Buffer& operator=(Buffer&& other) noexcept {                                              // move assign
        if (this != &other) {
            delete[] data_;
            data_ = std::exchange(other.data_, nullptr);
            size_ = std::exchange(other.size_, 0);
            ++g_count.moves;
        }
        return *this;
    }
    void swap(Buffer& o) noexcept {
        std::swap(size_, o.size_);
        std::swap(data_, o.data_);
    }
    int& operator[](std::size_t i) { return data_[i]; }
    std::size_t size() const { return size_; }
    const int* data() const { return data_; }

private:
    std::size_t size_;
    int* data_;
};

class Sensor {                           // "rule of 0": members manage themselves
public:
    Sensor(std::string name, std::vector<double> samples) : name_(std::move(name)), samples_(std::move(samples)) {}
    std::size_t count() const { return samples_.size(); }
private:
    std::string name_;
    std::vector<double> samples_;
};
}  // namespace

void topic_04_rule_of_five() {
    using learn::sub;
    learn::title("04 Rule of 0/3/5");
    g_count = {};

    sub("deep copy");
    Buffer a(3);
    a[0] = 7;
    Buffer b = a;                        // copy constructor
    b[0] = 99;
    std::cout << "  a[0]=" << a[0] << " b[0]=" << b[0] << " (independent memory)\n";
    EXPECT(a[0] == 7 && b[0] == 99 && a.data() != b.data());

    sub("move steals the buffer");
    Buffer c = std::move(a);             // move constructor: no allocation
    std::cout << "  after move: a.size()=" << a.size() << " c.size()=" << c.size() << '\n';
    EXPECT(a.size() == 0 && a.data() == nullptr && c[0] == 7);

    sub("vector growth uses noexcept moves");
    std::vector<Buffer> v;
    for (int i = 0; i < 5; ++i) v.emplace_back(100);
    std::cout << "  copies=" << g_count.copies << " moves=" << g_count.moves << '\n';
    EXPECT(g_count.copies == 1);         // only the explicit copy above

    sub("rule of 0");
    Sensor s1{"temp", {21.5, 22.0}};
    Sensor s2 = s1;                      // generated copy is correct: vector copies itself
    EXPECT(s2.count() == 2);
}
