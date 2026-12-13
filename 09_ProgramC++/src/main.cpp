// main.cpp - menu that runs the C++ topics.
//
//   ProgramCpp.exe           interactive menu
//   ProgramCpp.exe all       run every topic (exit code = number of failed checks)
//   ProgramCpp.exe 6 11      run topics 6 and 11
//   ProgramCpp.exe list      list topics
#include "topics.hpp"

#include <array>
#include <cstdio>
#include <cstdlib>
#include <functional>
#include <string_view>

namespace learn {
namespace {
int g_checks = 0, g_failed = 0;
}
void expect_impl(bool ok, const char* expr, const char* file, int line) {
    ++g_checks;
    if (ok) {
        std::cout << "    [ok]   " << expr << '\n';
    } else {
        ++g_failed;
        std::cout << "    [FAIL] " << expr << "   (" << file << ':' << line << ")\n";
    }
}
void title(const char* text) { std::cout << "\n================ " << text << " ================\n"; }
void sub(const char* text) { std::cout << "\n--- " << text << " ---\n"; }
int checks() { return g_checks; }
int failures() { return g_failed; }
}  // namespace learn

namespace {
struct Topic {
    int number;
    const char* name;
    void (*run)();
};

constexpr std::array kTopics{
    Topic{1, "Basics: iostream, namespaces, references, auto", topic_01_basics},
    Topic{2, "Functions, overloading, lambdas", topic_02_functions_lambdas},
    Topic{3, "Classes and objects", topic_03_classes},
    Topic{4, "Rule of 0/3/5: copy and move", topic_04_rule_of_five},
    Topic{5, "Operator overloading and <=>", topic_05_operator_overloading},
    Topic{6, "Inheritance, virtual functions, polymorphism", topic_06_inheritance_polymorphism},
    Topic{7, "Templates, variadic templates, concepts", topic_07_templates},
    Topic{8, "STL containers", topic_08_stl_containers},
    Topic{9, "Iterators, algorithms, ranges", topic_09_algorithms_ranges},
    Topic{10, "Strings, string_view, std::format", topic_10_strings_formatting},
    Topic{11, "Smart pointers and RAII", topic_11_smart_pointers_raii},
    Topic{12, "Exceptions and exception safety", topic_12_exceptions},
    Topic{13, "Move semantics and perfect forwarding", topic_13_move_semantics},
    Topic{14, "optional, variant, any, tuple, structured bindings", topic_14_vocabulary_types},
    Topic{15, "Concurrency: threads, mutex, atomic, futures", topic_15_concurrency},
    Topic{16, "File streams and std::filesystem", topic_16_files_filesystem},
    Topic{17, "Casts, enum class, constexpr, type traits", topic_17_casts_types_constexpr},
    Topic{18, "Design patterns in C++", topic_18_design_patterns},
    Topic{19, "chrono and random", topic_19_chrono_random},
    Topic{20, "C++20: concepts, ranges, span, <=>, consteval", topic_20_modern_cpp20},
    Topic{21, "Embedded and secure C++", topic_21_embedded_secure_cpp},
    Topic{22, "Standard C++11", topic_22_cpp11},
    Topic{23, "Standard C++14", topic_23_cpp14},
    Topic{24, "Standard C++17", topic_24_cpp17},
    Topic{25, "Standard C++20 (incl. coroutines)", topic_25_cpp20},
    Topic{26, "Standard C++23 (feature-tested)", topic_26_cpp23},
};

void list_topics() {
    for (const auto& t : kTopics) std::printf("  %2d. %s\n", t.number, t.name);
}
void run_topic(int n) {
    if (n >= 1 && n <= static_cast<int>(kTopics.size())) kTopics[static_cast<std::size_t>(n - 1)].run();
    else std::cout << "No topic " << n << '\n';
}
void run_all() {
    for (const auto& t : kTopics) t.run();
}
void summary() {
    std::cout << "\n==== " << learn::checks() << " checks, " << learn::failures() << " failed ====\n";
}
}  // namespace

int main(int argc, char** argv) {
    std::cout << "Learn C++ by example - " << kTopics.size() << " topics\n";
    if (argc > 1) {
        for (int i = 1; i < argc; ++i) {
            std::string_view a = argv[i];
            if (a == "all") run_all();
            else if (a == "list") list_topics();
            else run_topic(std::atoi(argv[i]));
        }
        summary();
        return learn::failures();
    }
    for (std::string line;;) {
        std::cout << '\n';
        list_topics();
        std::cout << "\nTopic number, 'a' for all, 'q' to quit: ";
        if (!std::getline(std::cin, line) || line.empty() || line[0] == 'q') break;
        if (line[0] == 'a') run_all();
        else run_topic(std::atoi(line.c_str()));
        summary();
    }
    return learn::failures();
}
