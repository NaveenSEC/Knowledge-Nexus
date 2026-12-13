# ProgramC: learn C by example

> [!WARNING]
> **Heads-up: how this content was made.** The information here is gathered from **publicly available documents**: vendor and standards documentation, open-source projects and papers, linked in each page's references. It was researched and written **with the help of Claude**, Anthropic's AI assistant. It can contain mistakes or be out of date, so check the linked original sources before you rely on it, especially for hardware steps marked ⛔ and for security decisions.

26 topics, from `printf` to secure and embedded C. Each topic is **one source file**. Its header comment is the lesson (concepts plus an ASCII diagram), and its body is a runnable demo that checks itself (`[ok]` / `[FAIL]`). Everything is standard C17, so the same code builds in **Visual Studio**, on **Linux**, and on a **Raspberry Pi**.

![How a C program is built and where its data lives](docs/C_Build_and_Memory.png)

![C data model: pointers, arrays, strings, structs, lists](docs/C_Pointers_and_Data.png)

## Learning path

| # | File | Concepts | Try this after reading |
|---|---|---|---|
| 01 | [01_basics.c](src/01_basics.c) | Program structure, `printf` specifiers, width/precision, escapes, `fgets`+`sscanf`, `snprintf` | Print a table of 5 sensors with aligned columns |
| 02 | [02_data_types.c](src/02_data_types.c) | Sizes, `limits.h`, `stdint.h`, literals, integer promotion, signed/unsigned trap, float precision | Print sizes on Windows vs a Raspberry Pi: why is `long` different? |
| 03 | [03_operators.c](src/03_operators.c) | Arithmetic, `++i` vs `i++`, short-circuit, bitwise, precedence trap, ternary, comma | Predict each line's output before running |
| 04 | [04_control_flow.c](src/04_control_flow.c) | `if`/`else`, `switch` fall-through, `for`/`while`/`do`, `break`/`continue`, FizzBuzz | Leap-year function; use it in `days_in_month` |
| 05 | [05_functions.c](src/05_functions.c) | Pass by value vs pointer, recursion and the call stack, `static` locals, variadic, returning structs | Write `average(int count, ...)` |
| 06 | [06_arrays.c](src/06_arrays.c) | Layout, `COUNT()`, decay to pointer, designated init, 2D row-major, matrix multiply | Transpose a 3×3 matrix in place |
| 07 | [07_pointers.c](src/07_pointers.c) | `&`, `*`, pointer arithmetic, `const` variants, `void *`, `**`, function pointers | Add `/` and `%` to the calculator table |
| 08 | [08_strings.c](src/08_strings.c) | `'\0'`, `string.h`, `snprintf`, `strtok`, `strtol` with error checks, `ctype.h` | Write `count_words()` and `is_palindrome()` |
| 09 | [09_structs_unions_enums.c](src/09_structs_unions_enums.c) | `struct`, `->`, padding and `offsetof`, tagged union, `enum`, bit-fields, flexible array member | Add a triangle to the `Shape` union |
| 10 | [10_dynamic_memory.c](src/10_dynamic_memory.c) | Stack vs heap, `malloc`/`calloc`/`realloc`/`free`, growable vector, 2D allocation, `memmove` | Add `vec_remove(index)` |
| 11 | [11_scope_storage.c](src/11_scope_storage.c) + [helper](src/11_scope_helper.c) | Scope, storage duration, linkage (`extern`, file `static`), `const`, `volatile` | Try to use `private_counter` from another file: read the linker error |
| 12 | [12_preprocessor.c](src/12_preprocessor.c) | Macros and their traps, `#`, `##`, predefined macros, `#if`, X-macros | Add a `CAN_ERROR_PASSIVE` state with one line |
| 13 | [13_file_io.c](src/13_file_io.c) | `fopen` modes, text vs binary, `fgets`, `fread`/`fwrite`, `fseek`/`ftell`, `perror` | Save and reload a list of `Employee` structs |
| 14 | [14_linked_list.c](src/14_linked_list.c) | Nodes, push front/back, remove with `Node **`, reverse, free | Add `insert_sorted()` |
| 15 | [15_stack_queue.c](src/15_stack_queue.c) | LIFO stack (bracket checker), ring-buffer FIFO (UART/CAN queue) | Make the ring buffer overwrite the oldest item when full |
| 16 | [16_sorting_searching.c](src/16_sorting_searching.c) | Insertion sort, quicksort, `qsort` comparators, binary search, `bsearch` | Count comparisons for each sort on 1,000 random ints |
| 17 | [17_bit_manipulation.c](src/17_bit_manipulation.c) | Set/clear/toggle/test, fields, `popcount`, endianness, byte swap, CAN signal decoding | Decode a 12-bit signal starting at bit 4 |
| 18 | [18_error_handling.c](src/18_error_handling.c) | Return codes, `errno`/`strerror`, `goto cleanup`, `assert`, `setjmp`/`longjmp` | Add an `ERR_IO` path that opens a file |
| 19 | [19_secure_coding.c](src/19_secure_coding.c) | Overflow, off-by-one, size and signed overflow, format strings, use-after-free, constant-time compare, wiping secrets (CWE / CERT C) | Build with `/fsanitize=address` and add an off-by-one: see it caught |
| 20 | [20_embedded_c.c](src/20_embedded_c.c) | `volatile` registers, GPIO, state machine, CRC-32 / CRC-8 J1850, Q15 fixed point, const tables | Port `gpio_init_output` to your STM32 Discovery board |
| 21 | [21_modern_c.c](src/21_modern_c.c) | `_Static_assert`, `_Generic`, `alignas`, anonymous unions, compound literals, C23 preview | Write `PRINT(x)` with `_Generic` for int, double and string |
| 22–26 | [C standards](standards/README.md) | **C89/C90, C99, C11, C17, C23**: one file per standard, each also compiled alone with exactly that `-std` | `bash standards/check_standards.sh` or `standards\check_standards.bat` |

## Run it in Visual Studio (Windows)

1. Install **Visual Studio 2026** (18.x, v145 toolset) with the **Desktop development with C++** workload.
2. Open **`ProgramC.sln`**. If asked to retarget, click OK.
3. Select **x64** and **Debug**, then press **Ctrl+F5**.
4. A menu appears: type a topic number, `a` for all, or `q` to quit.

To run without the menu, set **Project → Properties → Debugging → Command Arguments** to `all` (or for example `7 9`). The exit code is the number of failed checks.

Tips while learning:
- Set a breakpoint (F9) in a topic and step with F10 / F11. Watch variables, **Memory** windows (Debug → Windows → Memory) and the **Call Stack**. This is the best way to *see* pointers and the stack.
- Turn on AddressSanitizer: Project → Properties → C/C++ → General → **Enable Address Sanitizer = Yes**.

## Run it on Linux or a Raspberry Pi

```bash
cd Knowledge-Nexus/ProgramC
cmake -S . -B build && cmake --build build
./build/ProgramC all
# or with sanitizers:
gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined -Iinclude src/*.c -lm -o learnc && ./learnc all
```

All 145 checks pass with GCC and Clang, under AddressSanitizer and UBSan.

## Where to go next

- [Coding Rules](../10_Coding-Rules/): MISRA and CERT rules with compliant/non-compliant examples and real tool output.

- [ProgramC++](../09_ProgramC++/): the same style for modern C++.
- [Cryptography C projects](../06_Cryptography/C-Programs/): C with real Windows crypto APIs.
- [SHE project](../04_Hardware-Security-Module/SHE/): a complete C99 security module emulator with tests.
- [Home Lab](../01_Home-Lab/): run this code on your Raspberry Pis and the Discovery board.
