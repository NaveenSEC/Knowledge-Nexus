# C standards: C89 → C99 → C11 → C17 → C23

[← ProgramC](../README.md)

Each standard has its own topic file that uses **only that standard's features**. It runs in the normal menu (topics 22–26) and can also be **compiled alone with exactly that standard**, to prove which features belong to which version.

| Standard | ISO | `__STDC_VERSION__` | Topic file | Headline features | Removed / changed |
|---|---|---|---|---|---|
| **C89/C90** (ANSI C) | 9899:1990 | not defined | [22_c89_c90.c](../src/22_c89_c90.c) | Prototypes, `void`, `const`, `volatile`, standard library | — |
| C95 (Amd 1) | 9899/AMD1:1995 | `199409L` | (in 22) | Wide characters `<wchar.h>`, digraphs | — |
| **C99** | 9899:1999 | `199901L` | [23_c99.c](../src/23_c99.c) | `//`, `long long`, `<stdint.h>`, `bool`, `inline`, `restrict`, designated init, compound literals, flexible arrays, VLAs, `snprintf` | Implicit `int` removed |
| **C11** | 9899:2011 | `201112L` | [24_c11.c](../src/24_c11.c) | `_Static_assert`, `_Generic`, `_Alignas`, `_Noreturn`, anonymous unions, `_Atomic`, `<threads.h>`, Unicode literals | `gets()` removed; VLAs optional |
| **C17/C18** | 9899:2018 | `201710L` | [25_c17.c](../src/25_c17.c) | No new features: defect fixes. Shows feature-detection macros | `ATOMIC_VAR_INIT` obsolescent |
| **C23** | 9899:2024 | `202311L` | [26_c23.c](../src/26_c23.c) | `bool`/`static_assert` as keywords, `nullptr`, `typeof`, `constexpr`, `auto`, `[[attributes]]`, binary literals, digit separators, `#embed`, `<stdckdint.h>` | K&R definitions removed; two's complement required |

## Which compiler supports what

| Compiler | C89 | C99 | C11 | C17 | C23 |
|---|---|---|---|---|---|
| GCC | `-std=c89` | `-std=c99` | `-std=c11` | `-std=c17` | `-std=c2x` (GCC 9–13, partial) / `-std=c23` (GCC 14+) |
| Clang | `-std=c89` | `-std=c99` | `-std=c11` | `-std=c17` | `-std=c23` (Clang 18+, partial; more in 19+) |
| MSVC (Visual Studio 2026, v145) | default C mode | default C mode (no VLAs) | `/std:c11` | `/std:c17` | `/std:clatest` (partial) |
| Embedded (IAR, Arm Compiler 6, TI, Green Hills, Tasking) | yes | yes | mostly | mostly | check vendor notes |

## Run and check

**Visual Studio menu:** run `ProgramC` and choose 22–26. The project builds as C17, so topic 26 tells you C23 is not active.

**Each standard on its own:**
```bash
# Linux / Raspberry Pi / WSL, from 08_ProgramC/
bash standards/check_standards.sh
```
```bat
:: Windows: "Developer Command Prompt for VS 2026", from 08_ProgramC\
standards\check_standards.bat
```
```bash
# or with CMake (any platform): one executable per standard
cmake -S . -B build && cmake --build build --target c_standards && ctest --test-dir build -R std_
```

Results on this repo's test machine (GCC 13, Clang 18):

| Compiler | c89 | c99 | c11 | c17 | c23 |
|---|---|---|---|---|---|
| GCC 13 | ✅ 5/5 | ✅ 9/9 | ✅ 6/6 | ✅ | `-std=c23` not known (use `c2x`: then C23 parts are skipped) |
| Clang 18 | ✅ 5/5 | ✅ 9/9 | ✅ 6/6 | ✅ | ✅ 4/4 |

## Exercises

1. Compile `23_c99.c` with `-std=c89 -pedantic-errors` and read the errors: every one is a C99 feature.
2. Compile `24_c11.c` with `-std=c99`: which lines fail?
3. In `26_c23.c`, replace the `0xA5` fallback with `0b1010'0101` and compile with the newest compiler you have.
4. Which standard does your STM32 / QNX / Qualcomm toolchain default to? Print `__STDC_VERSION__` with topic 25 on each board.
