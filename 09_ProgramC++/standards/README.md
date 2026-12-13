# C++ standards: C++11 → C++14 → C++17 → C++20 → C++23

[← ProgramC++](../README.md)

Each standard has a topic file that uses **only that standard's features** (menu topics 22–26). Each one can also be compiled alone with exactly that standard. The C++23 file checks every feature with its **feature-test macro**, so it compiles everywhere and reports what your compiler supports.

| Standard | `__cplusplus` | Topic | Headline features | Where it matters |
|---|---|---|---|---|
| C++98/03 | `199711L` | — | Classes, templates, STL, exceptions | Legacy code |
| **C++11** | `201103L` | [22_cpp11.cpp](../src/22_cpp11.cpp) | `auto`, lambdas, move semantics, `nullptr`, `enum class`, smart pointers, `constexpr`, variadic templates, threads/atomics, `override`/`final` | The start of "modern C++" |
| **C++14** | `201402L` | [23_cpp14.cpp](../src/23_cpp14.cpp) | Generic lambdas, init-capture, relaxed `constexpr`, `make_unique`, binary literals, digit separators, variable templates | **AUTOSAR C++14** guidelines target this |
| **C++17** | `201703L` | [24_cpp17.cpp](../src/24_cpp17.cpp) | Structured bindings, `if constexpr`, folds, CTAD, `optional`/`variant`/`string_view`, `filesystem`, inline variables | Most automotive/QNX toolchains today |
| **C++20** | `202002L` | [25_cpp20.cpp](../src/25_cpp20.cpp) | Concepts, ranges, **coroutines**, modules, `<=>`, `span`, `format`, `consteval` | This course's default |
| **C++23** | `202302L` | [26_cpp23.cpp](../src/26_cpp23.cpp) | `std::expected`, `std::print`, deducing `this`, `ranges::to`, `if consteval`, `to_underlying`, `mdspan` | **MISRA C++:2023** targets C++17; C++23 support is still arriving |

## Compiler switches

| Compiler | C++11 | C++14 | C++17 | C++20 | C++23 |
|---|---|---|---|---|---|
| GCC | `-std=c++11` | `-std=c++14` | `-std=c++17` | `-std=c++20` | `-std=c++23` (GCC 11+, library features in 13/14) |
| Clang | `-std=c++11` | `-std=c++14` | `-std=c++17` | `-std=c++20` | `-std=c++23` (Clang 17+) |
| MSVC | (use `/std:c++14`) | `/std:c++14` | `/std:c++17` | `/std:c++20` | `/std:c++latest` |

**MSVC note:** add **`/Zc:__cplusplus`**, or MSVC reports `__cplusplus` as `199711L` whatever standard you choose. The project and CMake files in this repo already set it.

## Run and check

```bash
bash standards/check_standards.sh                       # Linux / Pi / WSL, from 09_ProgramC++/
cmake -S . -B build && cmake --build build --target cpp_standards && ctest --test-dir build -R std_
```
```bat
standards\check_standards.bat                           :: Developer Command Prompt for VS 2022
```

Results on the test machine (GCC 13, Clang 18):

| Compiler | c++11 | c++14 | c++17 | c++20 | c++23 |
|---|---|---|---|---|---|
| GCC 13 | ✅ 5/5 | ✅ 5/5 | ✅ 9/9 | ✅ 4/4 | ✅ 3 of 5 features available |
| Clang 18 (libstdc++ 13) | ✅ 5/5 | ✅ 5/5 | ✅ 9/9 | ✅ 4/4 | ✅ 2 of 5 features available |

## Exercises

1. Compile `24_cpp17.cpp` with `-std=c++14`: each error is a C++17 feature. Name them.
2. Rewrite `sum_all` from the C++11 file as a C++17 fold expression.
3. Rewrite the C++23 `parse_hex` with `std::optional` (C++17): what information is lost?
4. On the Dragon Q6A or a Pi, run `check_standards.sh` and compare with the table above.
