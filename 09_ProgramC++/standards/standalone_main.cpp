// standalone_main.cpp - run ONE topic on its own so it can be compiled with a specific -std flag (C++11 or newer).
//   g++ -std=c++14 -Iinclude -DSTANDALONE_TOPIC=topic_23_cpp14 standards/standalone_main.cpp src/23_cpp14.cpp
#include "topics.hpp"

#ifndef STANDALONE_TOPIC
#error "define STANDALONE_TOPIC, e.g. -DSTANDALONE_TOPIC=topic_23_cpp14"
#endif

namespace learn {
namespace { int g_checks = 0, g_failed = 0; }
void expect_impl(bool ok, const char* expr, const char* file, int line) {
    ++g_checks;
    if (ok) std::cout << "    [ok]   " << expr << '\n';
    else { ++g_failed; std::cout << "    [FAIL] " << expr << "   (" << file << ':' << line << ")\n"; }
}
void title(const char* t) { std::cout << "\n================ " << t << " ================\n"; }
void sub(const char* t) { std::cout << "\n--- " << t << " ---\n"; }
int checks() { return g_checks; }
int failures() { return g_failed; }
}  // namespace learn

int main() {
    STANDALONE_TOPIC();
    std::cout << "\n==== " << learn::checks() << " checks, " << learn::failures() << " failed ====\n";
    return learn::failures();
}
