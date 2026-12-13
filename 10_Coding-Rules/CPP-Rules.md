# C++ coding rules: MISRA C++:2023, AUTOSAR C++14, CERT C++

[← Coding Rules](README.md)

## Which one?

| Standard | Base language | Status | Use when |
|---|---|---|---|
| **MISRA C++:2023** | C++17 | Current MISRA C++ standard; merges AUTOSAR C++14 into the MISRA framework | New safety-related C++ (automotive, industrial) |
| **AUTOSAR C++14** (2017–2019) | C++14 | Superseded by MISRA C++:2023, still in many existing projects | Adaptive AUTOSAR projects started before 2023 |
| MISRA C++:2008 | C++03 | Legacy | Old code bases |
| **SEI CERT C++** | C++14 | Maintained wiki, free | Security of any C++ code |
| C++ Core Guidelines | C++17/20 | Free, tool support in clang-tidy and MSVC | Modern style in non-certified code |

## Themes shared by MISRA C++:2023 and AUTOSAR C++14

| Theme | Rule idea | Why | In [compliant.cpp](examples-cpp/src/compliant.cpp) |
|---|---|---|---|
| Resource ownership | No raw `new`/`delete` in normal code; RAII and smart pointers | Leaks, double delete | `make_unique<Derived>()`, `make_unique<int[]>` |
| Special members | Define all or none of the copy/move/destructor functions (rule of 0/5) | Shallow copies | `Base` deletes copy/move explicitly |
| Polymorphism | Base classes with virtual functions get a virtual (or protected) destructor; overriders use `override`/`final` | UB on delete, silent non-override | `virtual ~Base()`, `override`, `final` |
| Casts | No C-style casts; no `reinterpret_cast` in normal code; avoid `const_cast` | Hidden conversions | `static_cast<double>` |
| Conversions | No implicit narrowing; check ranges before converting | Truncation | range check in `parse_port` |
| Exceptions | Throw objects derived from `std::exception`; catch by reference; no exceptions escaping destructors or `main` | Slicing, `std::terminate` | `ConfigError`, `catch (const ConfigError&)` |
| Dynamic memory | Avoid dynamic allocation after initialisation in real-time code | Fragmentation, timing | `std::array` in `Buffer` |
| Variadics | No C-style `...` functions; use variadic templates | No type checking | `sum_values(Ts...)` |
| Control flow | Braces on every body, `switch` with `default`, no `goto`, limited recursion | Same as MISRA C | ProgramC++ topics |
| Library | Avoid `<cstdlib>` `rand`, `atoi`, `exit`; `<csetjmp>`; `<csignal>` | Unsafe or UB-prone | `<random>`, `std::stoul` + checks |

## SEI CERT C++: key rules

| Rule | Topic | Non-compliant ([noncompliant.cpp](examples-cpp/analysis/noncompliant.cpp)) | clang-tidy check |
|---|---|---|---|
| **OOP50-CPP** | Don't invoke virtual functions from constructors/destructors | `Sensor() { init(); }` | `clang-analyzer-optin.cplusplus.VirtualCall` |
| **OOP52-CPP** | Don't delete a polymorphic object without a virtual destructor | `~Base() {}` + `delete b` | `cppcoreguidelines-virtual-class-destructor` |
| **OOP54-CPP** | Handle self-copy-assignment gracefully | `delete[] p; ... o.p[i]` | `cert-oop54-cpp` |
| **MEM51-CPP** | Properly deallocate dynamically allocated resources | `new int[10]` + `delete` | `clang-analyzer-unix.MismatchedDeallocator` |
| **DCL50-CPP** | Don't define a C-style variadic function | `int log_values(int, ...)` | `cert-dcl50-cpp` |
| **ERR58-CPP** | Handle all exceptions thrown before `main()` begins | throwing static initialiser | `cert-err58-cpp` |
| **ERR61-CPP** | Catch exceptions by lvalue reference | `catch (std::string e)` | `misc-throw-by-value-catch-by-reference` |
| **CTR50-CPP** | Container indexes and iterators must be valid | `v[v.size()]` | analyzer / `.at()` |
| **MSC50-CPP / MSC51-CPP** | Don't use `std::rand()`; seed engines properly | `std::rand()` | `cert-msc50-cpp`, `cert-msc51-cpp` |
| **EXP53-CPP** | Don't read uninitialised memory | | `clang-analyzer-core.uninitialized.*` |
| **CON50-CPP / CON51-CPP** | Don't destroy a locked mutex; release locks on exceptions | | use `std::lock_guard` |

## Real tool output on `noncompliant.cpp`

`clang-tidy analysis/noncompliant.cpp -checks='-*,cert-*,cppcoreguidelines-*,modernize-use-override,bugprone-*,clang-analyzer-*' -- -std=c++17` (clang-tidy 18):

| Line | Finding |
|---|---|
| 9, 13 | destructor of `Base`/`Derived` is public and non-virtual |
| 15 | annotate this function with `override` |
| 20, 30, 49 | raw owning pointers: use a smart pointer |
| 24 | **call to virtual method `Sensor::init` during construction** (OOP50-CPP) |
| 31 | **memory allocated by `new[]` deallocated by `delete`** (MEM51-CPP) |
| 34 | **C-style variadic function** (cert-dcl50-cpp) |
| 43 | `rand()` has limited randomness (cert-msc50-cpp) |
| 47 | **operator= does not handle self-assignment** (cert-oop54-cpp) |
| 50 | assigned value is garbage or undefined |
| 63 | empty catch hides issues |
| 71 | **static initialisation may throw** (cert-err58-cpp) |

The same checks report **0 warnings** on `compliant.cpp`.
