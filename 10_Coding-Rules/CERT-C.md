# SEI CERT C Coding Standard

[← Coding Rules](README.md) · Source: [SEI CERT C wiki](https://wiki.sei.cmu.edu/confluence/display/c) (free)

## How CERT is organised

- **Rule IDs** are `AAA##-C`: a three-letter area plus a number. `-C` means C, `-CPP` means C++.
- **Rules** (numbers 30–99) must be followed. **Recommendations** (01–29) are good practice.
- Each rule has a **risk assessment**: *Severity* (1–3) × *Likelihood* (1–3) × *Remediation cost* (1–3) = **Priority** 1–27, grouped into **Levels L1** (fix first, priority 12–27), L2 (6–9) and L3 (1–4).

| Area | Meaning | Area | Meaning |
|---|---|---|---|
| PRE | Preprocessor | MEM | Memory management |
| DCL | Declarations | FIO | Input/output |
| EXP | Expressions | ENV | Environment |
| INT | Integers | SIG | Signals |
| FLP | Floating point | ERR | Error handling |
| ARR | Arrays | CON | Concurrency |
| STR | Strings | MSC | Miscellaneous |
| POS / WIN | POSIX / Windows specific | API | API design (recommendations) |

## The rules behind most real vulnerabilities

| Rule | What goes wrong | Non-compliant | Compliant ([compliant.c](examples-c/src/compliant.c)) | CWE |
|---|---|---|---|---|
| **STR31-C** Guarantee enough space for strings and the null terminator | Stack/heap overflow | `strcpy(dst, src)` | length check + `memcpy` (`copy_name`) | 120, 787 |
| **ARR30-C** No out-of-bounds pointers or subscripts | Overflow | `a[n]` with unchecked `n` | check index against length | 119 |
| **INT30-C** Unsigned operations must not wrap (where it matters) | Short buffers from wrapped sizes | `n * size` | `n <= SIZE_MAX / size` first | 190 |
| **INT32-C** Signed operations must not overflow | UB, logic bypass | `x * 1000` | pre-check against `INT32_MAX / 1000` (`scale_checked`) | 190 |
| **INT33-C** No division or remainder by zero | Crash/DoS | `a / b` | `b != 0` and not `INT_MIN / -1` | 369 |
| **EXP33-C** Don't read uninitialised memory | Info leak, UB | use before set | initialise at definition | 457 |
| **EXP34-C** Don't dereference NULL | Crash, sometimes code exec in kernels | `p = malloc(..); p[0] = 1;` | check before use | 476 |
| **MEM30-C** Don't access freed memory | **Use-after-free**: exploitable | `free(s); s[0] = 'x';` | set pointer to NULL after free | 416 |
| **MEM31-C** Free dynamically allocated memory when done | Leak → DoS | forgotten `free` | single cleanup path | 401 |
| **MEM35-C** Allocate enough memory for an object | Heap overflow | `malloc(n * sizeof(int))` unchecked | overflow-checked size (`make_buffer`) | 131 |
| **FIO30-C** Exclude user input from format strings | Memory read/write via `%n` | `printf(user)` | `printf("%s", user)` | 134 |
| **FIO42-C** Close files when no longer needed | Handle exhaustion | `fopen` without `fclose` | always `fclose`, check its result | 404 |
| **ERR33-C** Detect and handle standard library errors | Silent failure | ignored `fopen`/`malloc` result | check every result | 252 |
| **ERR34-C** Detect errors when converting strings to numbers | Wrong values accepted | `atoi("12x")` = 12 | `strtol` + `errno` + end pointer (`parse_u16`) | 676 |
| **MSC30-C / MSC32-C** Don't use `rand()`; seed properly | Predictable keys/nonces | `rand()` | OS CSPRNG (`BCryptGenRandom`, `getrandom`) | 338 |
| **MSC41-C** Never hard-code sensitive information | Key extraction from firmware | `const char key[] = "..."` | keys in HSM/SHE slots | 259, 798 |
| **ENV33-C** Don't call `system()` | Command injection | `system(cmd)` | `execve` with fixed path/args, or no shell at all | 78 |
| **CON32-C / CON43-C** Avoid data races | Corrupted state | unsynchronised shared data | mutex / atomics ([ProgramC++ topic 15](../09_ProgramC++/src/15_concurrency.cpp)) | 362 |
| **POS54-C** Detect and handle POSIX errors | As ERR33-C | | | |

## Real tool output

`clang-tidy analysis/noncompliant.c -checks='-*,cert-*,bugprone-*,clang-analyzer-security.*,clang-analyzer-unix.*'`:

| Line | Finding | Rule |
|---|---|---|
| 22 | `strcpy` has no bounds on the destination | STR31-C |
| 27 | `switch` without a `default` | MISRA 16.4 (bugprone) |
| 54 | **use of memory after it is freed** | MEM30-C |
| 59 | assignment inside an `if` condition | MISRA 13.4 / EXP45-C |
| 73 | return value of `fopen` ignored | **cert-err33-c** |
| 85 | `rand()` has limited randomness | **cert-msc30-c** |

## CERT and automotive

ISO/SAE 21434 (clause 10, product development) expects secure coding guidelines and evidence that they were applied. CERT C is the usual choice for the security part, often combined with MISRA C:2012 Amendment 1/2 (security-oriented rules) and checked by the same static-analysis run.
