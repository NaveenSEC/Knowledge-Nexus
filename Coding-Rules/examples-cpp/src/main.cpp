// main.cpp - COMPLIANT versions of common SEI CERT C++ rules and MISRA C++:2023 / AUTOSAR C++14 themes.
// The non-compliant versions are in ../analysis/noncompliant.cpp (for the analysis tools only).
#include "rules.hpp"

#include <cstdio>

namespace rules {
namespace {
int g_failed = 0;
}
void check(bool ok, const std::string& rule, const std::string& what) {
    std::printf("  [%s] %-24s %s\n", ok ? "ok  " : "FAIL", rule.c_str(), what.c_str());
    if (!ok) { ++g_failed; }
}
int failures() { return g_failed; }
}  // namespace rules

int main() {
    std::cout << "Coding rules: compliant C++ examples (CERT C++ / MISRA C++:2023 / AUTOSAR C++14)\n";
    rules::demo_classes_and_lifetime();
    rules::demo_memory_and_ownership();
    rules::demo_types_and_casts();
    rules::demo_errors_and_exceptions();
    rules::demo_containers_and_randomness();
    std::cout << "\n==== " << rules::failures() << " failed ====\n";
    return (rules::failures() == 0) ? 0 : 1;
}
