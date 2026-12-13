// noncompliant.cpp - DELIBERATELY BAD C++ for rule-checking tools. Never compiled into the program.
// Each block breaks a SEI CERT C++ rule and/or a MISRA C++:2023 / AUTOSAR C++14 guideline theme.
//   clang-tidy analysis/noncompliant.cpp -checks='-*,cert-*,cppcoreguidelines-*,bugprone-*,clang-analyzer-*' -- -std=c++17
#include <cstdarg>
#include <cstdlib>
#include <string>
#include <vector>

struct Base {                                    // CERT OOP52-CPP: polymorphic base without virtual destructor
    virtual void run() {}
    ~Base() {}
};
struct Derived : Base {
    std::vector<int> data{1, 2, 3};
    void run() {}                                // missing 'override' (MISRA C++ / AUTOSAR: use override)
};

void delete_through_base() {
    Base* b = new Derived();                     // raw new/delete (MISRA C++ / AUTOSAR: use RAII / smart pointers)
    delete b;                                    // Derived::data never destroyed -> undefined behaviour
}

struct Sensor {
    Sensor() { init(); }                         // CERT OOP50-CPP: virtual call from a constructor
    virtual ~Sensor() = default;
    virtual void init() {}
};

void wrong_delete() {
    int* arr = new int[10];
    delete arr;                                  // CERT MEM51-CPP: new[] must be paired with delete[]
}

int log_values(int count, ...) {                 // CERT DCL50-CPP: C-style variadic function
    va_list ap;
    va_start(ap, count);
    int sum = 0;
    for (int i = 0; i < count; ++i) sum += va_arg(ap, int);
    va_end(ap);
    return sum;
}

int key() { return std::rand(); }                // CERT MSC50-CPP: std::rand() for anything that matters

struct Buffer {
    int* p = new int[4];
    Buffer& operator=(const Buffer& o) {         // CERT OOP54-CPP: self-assignment frees then reads o.p
        delete[] p;
        p = new int[4];
        for (int i = 0; i < 4; ++i) p[i] = o.p[i];
        return *this;
    }
    ~Buffer() { delete[] p; }
};

double ratio(int a, int b) {
    return (double)a / b;                        // C-style cast (MISRA C++ / AUTOSAR: use static_cast)
}

void catch_by_value() {
    try {
        throw std::string("error");              // throwing a non-exception type
    } catch (std::string e) {                    // CERT ERR61-CPP: catch by value slices / copies
    }
}

int out_of_range(const std::vector<int>& v) {
    return v[v.size()];                          // CERT CTR50-CPP: index one past the end
}

static std::string g_name = std::string(1000, 'x');   // CERT ERR58-CPP: static init may throw before main
