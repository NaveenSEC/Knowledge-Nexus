#!/usr/bin/env bash
# Compile and run each C++ standard's topic with exactly that standard (GCC and Clang).
# Usage (from 09_ProgramC++/):  bash standards/check_standards.sh
set -u
cd "$(dirname "$0")/.."
run() {
  if out=$("$1" -std="$2" -Wall -Wextra -Wpedantic -Iinclude -DSTANDALONE_TOPIC="$4" standards/standalone_main.cpp "src/$3.cpp" -pthread -o /tmp/std_check 2>&1); then
    printf "%-8s -std=%-6s %-10s %s\n" "$1" "$2" "$3" "$(/tmp/std_check | tail -1)"
  else
    printf "%-8s -std=%-6s %-10s NOT SUPPORTED by this compiler\n" "$1" "$2" "$3"; echo "$out" | grep -m2 error | sed 's/^/           /'
  fi
}
for cc in g++ clang++; do
  command -v $cc >/dev/null || continue
  run $cc c++11 22_cpp11 topic_22_cpp11
  run $cc c++14 23_cpp14 topic_23_cpp14
  run $cc c++17 24_cpp17 topic_24_cpp17
  run $cc c++20 25_cpp20 topic_25_cpp20
  run $cc c++23 26_cpp23 topic_26_cpp23
done
