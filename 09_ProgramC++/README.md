# ProgramC++: learn modern C++ by example

> [!WARNING]
> **Heads-up: how this content was made.** The information here is gathered from **publicly available documents**: vendor and standards documentation, open-source projects and papers, linked in each page's references. It was researched and written **with the help of Claude**, Anthropic's AI assistant. It can contain mistakes or be out of date, so check the linked original sources before you rely on it, especially for hardware steps marked ⛔ and for security decisions.

26 topics, from `std::cout` to C++20 and embedded/secure C++. Each topic is **one source file**. Its header comment is the lesson (concepts plus an ASCII diagram), and its body is a runnable demo that checks itself (`[ok]` / `[FAIL]`). The code is standard **C++20**, building in **Visual Studio 2022**, on **Linux** and on a **Raspberry Pi**.

![C++ object model](docs/Cpp_Object_Model.png)

![C++ ownership, RAII and STL](docs/Cpp_Ownership_and_STL.png)

## Learning path

| # | File | Concepts | Try this after reading |
|---|---|---|---|
| 01 | [01_basics.cpp](src/01_basics.cpp) | iostream, namespaces, references, `auto`, brace init, range-for, `std::string` | Rewrite C topic 01 with streams |
| 02 | [02_functions_lambdas.cpp](src/02_functions_lambdas.cpp) | Overloading, default args, `constexpr`, lambdas and captures, generic lambdas, `std::function` | Sort a vector of names by length with a lambda |
| 03 | [03_classes.cpp](src/03_classes.cpp) | Encapsulation, invariants, constructors, init lists, destructor order, `const` members, `static` members, `friend` | Add `transfer_to(BankAccount&, amount)` |
| 04 | [04_rule_of_five.cpp](src/04_rule_of_five.cpp) | Deep copy, copy-and-swap, move constructor/assignment, `noexcept`, rule of 0 | Remove the move constructor: count the copies in the vector test |
| 05 | [05_operator_overloading.cpp](src/05_operator_overloading.cpp) | `+=`/`+`, unary `-`, `<<`, `==` default, `<=>`, `operator()`, `operator[]` | Add `Vec2::length()` and `operator*` (dot product) |
| 06 | [06_inheritance_polymorphism.cpp](src/06_inheritance_polymorphism.cpp) | Abstract base, `virtual`/`override`/`final`, virtual destructor, `dynamic_cast`, slicing, vtables | Add a `Triangle` without touching the loop |
| 07 | [07_templates.cpp](src/07_templates.cpp) | Function/class templates, non-type params, specialisation, variadic, folds, **concepts** | Make `RingBuffer` overwrite when full (template flag) |
| 08 | [08_stl_containers.cpp](src/08_stl_containers.cpp) | array, vector, deque, list, map, unordered_map, set, stack, queue, priority_queue: complexity table | Count words in a text file with `unordered_map` |
| 09 | [09_algorithms_ranges.cpp](src/09_algorithms_ranges.cpp) | Iterators, `accumulate`, `count_if`, `transform`, erase-remove / `erase_if`, `unique`, **ranges/views** | Rewrite a raw loop from the C course with algorithms |
| 10 | [10_strings_formatting.cpp](src/10_strings_formatting.cpp) | `find`/`substr`/`replace`, `starts_with`, `string_view` split, `stoi`, `stringstream`, **`std::format`** | Parse `"ID=0x7E0;LEN=8"` into a struct |
| 11 | [11_smart_pointers_raii.cpp](src/11_smart_pointers_raii.cpp) | RAII, `unique_ptr`, `shared_ptr`, `weak_ptr` cycles, custom deleters | Turn the parent pointer into `shared_ptr` and see the leak counter |
| 12 | [12_exceptions.cpp](src/12_exceptions.cpp) | throw/catch order, custom exceptions, stack unwinding, strong guarantee, `noexcept` | Add a retry loop around `read_sensor` |
| 13 | [13_move_semantics.cpp](src/13_move_semantics.cpp) | lvalue/rvalue, `std::move`, copy elision, `emplace_back`, perfect forwarding, sink params | Write `make_unique`-style `make<T>(args...)` |
| 14 | [14_vocabulary_types.cpp](src/14_vocabulary_types.cpp) | `optional`, `variant` + `visit` (overloaded lambdas), `any`, `tuple`, structured bindings | Add a `Calibrating` state to `Reading` |
| 15 | [15_concurrency.cpp](src/15_concurrency.cpp) | `thread`, `mutex`, `lock_guard`, `atomic`, `condition_variable` producer/consumer, `async`/`future` | Remove the lock and run several times (or with ThreadSanitizer) |
| 16 | [16_files_filesystem.cpp](src/16_files_filesystem.cpp) | `ofstream`/`ifstream`, binary I/O, `std::filesystem` paths, directories, iteration | List the 5 largest files in a folder |
| 17 | [17_casts_types_constexpr.cpp](src/17_casts_types_constexpr.cpp) | The four casts, `std::bit_cast`, `enum class` flags, `constexpr`/`consteval`, `if constexpr`, type traits | Generate a full CRC-32 table at compile time |
| 18 | [18_design_patterns.cpp](src/18_design_patterns.cpp) | Singleton, factory, observer, strategy, CRTP | Add an "unsubscribe" to the observer |
| 19 | [19_chrono_random.cpp](src/19_chrono_random.cpp) | Typed durations, `steady_clock` timing, seeded `mt19937`, distributions, `random_device` | Benchmark `vector` vs `list` traversal |
| 20 | [20_modern_cpp20.cpp](src/20_modern_cpp20.cpp) | Designated init, `std::span`, `<bit>`, `[[nodiscard]]`, `using enum`, `constinit`, C++23 preview | Rewrite a pointer+length function with `std::span` |
| 21 | [21_embedded_secure_cpp.cpp](src/21_embedded_secure_cpp.cpp) | Strong types, constexpr CRC tables, checked arithmetic, `narrow<>`, register wrapper, no-heap strings, secret wiping | Add `Celsius` and `Fahrenheit` strong types with a conversion |
| 22–26 | [C++ standards](standards/README.md) | **C++11, 14, 17, 20 (coroutines), 23 (feature-tested)**: one file per standard, each also compiled alone | `bash standards/check_standards.sh` or `standards\check_standards.bat` |

## Run it in Visual Studio (Windows)

1. Visual Studio 2026 (18.x, v145 toolset) with **Desktop development with C++**.
2. Open **`ProgramCpp.sln`** (the project is set to **C++20**).
3. Select **x64 / Debug** and press **Ctrl+F5**. Pick a topic from the menu, or set Command Arguments to `all`.

Debugging tips: set a breakpoint inside a constructor or destructor in topics 03/04/11 and watch the **Call Stack** as objects are created and destroyed. Use the **Locals** window to see `vptr` in topic 06.

## Run it on Linux or a Raspberry Pi

```bash
cd Knowledge-Nexus/ProgramC++
cmake -S . -B build && cmake --build build -j4
./build/ProgramCpp all
# sanitizers:
g++ -std=c++20 -g -fsanitize=address,undefined -Iinclude src/*.cpp -pthread -o learncpp && ./learncpp all
g++ -std=c++20 -g -fsanitize=thread -Iinclude src/*.cpp -pthread -o learncpp_t && ./learncpp_t 15
```

Needs GCC 12+ or Clang 16+. With GCC 12 (Raspberry Pi OS Bookworm) topic 10 falls back from `std::format` to `snprintf` automatically. All 145 checks pass under AddressSanitizer, UBSan and ThreadSanitizer.

## Where to go next

- [Coding Rules](../10_Coding-Rules/): MISRA and CERT rules with compliant/non-compliant examples and real tool output.

- [ProgramC](../08_ProgramC/): the C foundations used here.
- [Cryptography C++ project](../06_Cryptography/CPP-Programs/): RAII wrappers over real Windows crypto APIs.
- [AI Agents: Tiny LLM Agent](../11_AI-Agents/Tiny_LLM_Agent/) and [Home Lab](../01_Home-Lab/) for projects to apply it to.
