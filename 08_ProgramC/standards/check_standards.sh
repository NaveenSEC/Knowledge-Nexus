#!/usr/bin/env bash
# Compile and run each standard's topic with exactly that standard, with GCC and Clang.
# Usage (from 08_ProgramC/):  bash standards/check_standards.sh
set -u
cd "$(dirname "$0")/.."
run() {  # compiler std file function
  if out=$("$1" -std="$2" -Wall -Wextra -Wpedantic -Iinclude -DSTANDALONE_TOPIC="$4" standards/standalone_main.c "src/$3.c" -lm -o /tmp/std_check 2>&1); then
    printf "%-6s -std=%-5s %-12s %s\n" "$1" "$2" "$3" "$(/tmp/std_check | tail -1)"
  else
    printf "%-6s -std=%-5s %-12s NOT SUPPORTED by this compiler\n" "$1" "$2" "$3"; echo "$out" | head -2 | sed 's/^/         /'
  fi
}
for cc in gcc clang; do
  command -v $cc >/dev/null || continue
  run $cc c89 22_c89_c90 topic_22_c89_c90
  run $cc c99 23_c99     topic_23_c99
  run $cc c11 24_c11     topic_24_c11
  run $cc c17 25_c17     topic_25_c17
  run $cc c23 26_c23     topic_26_c23
done
