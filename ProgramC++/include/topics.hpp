// topics.hpp - shared declarations for the C++ learning project (kept C++11-compatible for topics 22-26).
// Every topic lives in its own file in src/ and exposes one function: topic_NN_name().
#pragma once

#include <iostream>
#include <string>

namespace learn {

// EXPECT(cond) prints [ok] or [FAIL] with the expression text and counts the result.
void expect_impl(bool ok, const char* expr, const char* file, int line);
void title(const char* text);
void sub(const char* text);
int checks();
int failures();

}  // namespace learn

#define EXPECT(cond) ::learn::expect_impl(static_cast<bool>(cond), #cond, __FILE__, __LINE__)

void topic_01_basics();
void topic_02_functions_lambdas();
void topic_03_classes();
void topic_04_rule_of_five();
void topic_05_operator_overloading();
void topic_06_inheritance_polymorphism();
void topic_07_templates();
void topic_08_stl_containers();
void topic_09_algorithms_ranges();
void topic_10_strings_formatting();
void topic_11_smart_pointers_raii();
void topic_12_exceptions();
void topic_13_move_semantics();
void topic_14_vocabulary_types();
void topic_15_concurrency();
void topic_16_files_filesystem();
void topic_17_casts_types_constexpr();
void topic_18_design_patterns();
void topic_19_chrono_random();
void topic_20_modern_cpp20();
void topic_21_embedded_secure_cpp();
void topic_22_cpp11();
void topic_23_cpp14();
void topic_24_cpp17();
void topic_25_cpp20();
void topic_26_cpp23();
