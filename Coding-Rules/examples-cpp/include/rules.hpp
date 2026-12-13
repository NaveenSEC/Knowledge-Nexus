// rules.hpp - compliant C++ examples for the coding-rules course.
#pragma once

#include <iostream>
#include <string>

namespace rules {
void check(bool ok, const std::string& rule, const std::string& what);
int failures();
void demo_classes_and_lifetime();
void demo_memory_and_ownership();
void demo_types_and_casts();
void demo_errors_and_exceptions();
void demo_containers_and_randomness();
}  // namespace rules
