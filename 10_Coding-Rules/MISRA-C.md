# MISRA C (2012 / 2023)

[← Coding Rules](README.md)

> MISRA documents are copyrighted. The rule **numbers and topics** below are used for reference, and the explanations are written in our own words. For the exact rule text, buy the MISRA C PDF (misra.org.uk). With `cppcheck --rule-texts=<file>`, you can show your licensed texts in tool output.

## Structure

| Term | Meaning |
|---|---|
| **Directive** (Dir x.y) | Process-level requirement that a tool can't fully check (e.g. "document implementation-defined behaviour") |
| **Rule** (x.y) | A precise, mostly checkable requirement on the source code |
| **Mandatory** | Must always be followed, no deviations |
| **Required** | Must be followed unless a formal **deviation** is approved |
| **Advisory** | Recommended; may be disapplied without a formal deviation, but record it |
| **Decidable / Undecidable** | Whether a tool can always tell if the rule is broken |
| **Single TU / System** | Whether checking needs one file or the whole program |
| **Essential type model** | MISRA's stricter view of types (Boolean, character, signed, unsigned, enum, floating) that drives rules 10.x |

Versions: MISRA C:2004 (C90) → **MISRA C:2012** (C90/C99) → Amendment 1 (security rules, 2016) → Amendment 2 (C11/C17 support) → Amendments 3 and 4 (2022–2023) → **MISRA C:2023** (consolidates 2012 + all amendments) → MISRA C:2025.

## The rule groups you meet every day

| Group | Examples (number → idea) | Why it exists | In our code |
|---|---|---|---|
| **Dir 4.x: code design** | 4.1 minimise run-time failures · 4.6 use size-specific typedefs · 4.12 no dynamic memory | Unbounded or unpredictable behaviour can't be shown safe | `rules.h` uses `int32_t`; static pool in `compliant.c` |
| **1.x: standard C** | 1.3 no undefined or critical unspecified behaviour | UB means "anything can happen" | All of [ProgramC topic 19](../08_ProgramC/src/19_secure_coding.c) |
| **2.x: unused code** | 2.1 no unreachable code · 2.2 no dead code · 2.7 no unused parameters | Hidden logic, review noise | `unreachable_code()` in noncompliant.c |
| **5.x: identifiers** | distinct names, no shadowing, no reuse of library names | Wrong variable used | ProgramC topic 11 shows shadowing |
| **7.x: literals** | 7.1 **no octal** constants · 7.2 `U` suffix on unsigned · 7.3 no lowercase `l` suffix · 7.4 string literals only to `const char *` | `010` is 8, `1l` looks like 11 | `g_mode = 010` flagged by cppcheck |
| **8.x: declarations** | 8.4 declaration visible before an external definition · 8.7 use `static` if only one file uses it · 8.9 define objects in the smallest block scope · 8.13 pointer to `const` when possible | Linkage mistakes, accidental globals | 13 × 8.4 findings in noncompliant.c |
| **10.x: essential types** | 10.1 operand types appropriate · 10.3 no assignment to a narrower or different category · 10.4 both operands same category (no signed/unsigned mix) | Integer promotion surprises (`-1 < 1u` is false) | `compare_unsigned()` → 10.4 |
| **11.x: pointer conversions** | 11.3 no casts between different object pointer types · 11.5 no cast from `void *` to object pointer · 11.8 never cast away `const`/`volatile` | Alignment faults, aliasing UB | `malloc` result → 11.5 |
| **12.x: expressions** | 12.1 make precedence explicit · 12.2 shift amount in range · 12.3 no comma operator | `a & b == c` | factorial ternary → 12.1 |
| **13.x: side effects** | 13.2 no order-dependent side effects · 13.4 don't use an assignment's result · 13.5 no side effects on the right of `&&`/`\|\|` | `i = i++`, `if (a = 5)` | `check()` → 13.4 |
| **14.x: control expressions** | 14.3 no invariant conditions · 14.4 `if`/loop conditions must be essentially Boolean | `if (x)` with an int, `if (a = 5)` | `check()` → 14.4 |
| **15.x: control flow** | 15.1 avoid `goto` (adv.) · 15.5 single exit (adv.) · 15.6 braces on every body · 15.7 `else if` chains end with `else` | "goto fail" style bugs | 15.5 findings |
| **16.x: switch** | 16.3 every clause ends with `break` · 16.4 `default` present · 16.6 at least two clauses | Accidental fall-through | `status_to_text()` → 16.3, 16.4, 16.6 |
| **17.x: functions** | 17.1 no `<stdarg.h>` · 17.2 **no recursion** · 17.7 use (or `(void)`-cast) every return value · 17.8 don't modify parameters | Stack bounds, ignored errors | factorial → 17.2; `strlen("x")` → 17.7 |
| **18.x: pointers and arrays** | 18.1 pointer arithmetic stays inside the array · 18.4 avoid `+`/`-` on pointers (adv.) · 18.8 no VLAs | Buffer overflows | ProgramC topic 06/07 |
| **19.x: overlapping storage** | 19.1 no overlapping copy · 19.2 avoid `union` (adv.) | `memcpy` overlap UB | ProgramC topic 10 uses `memmove` |
| **20.x: preprocessor** | 20.7 parenthesise macro parameters · 20.10 avoid `#`/`##` (adv.) | `SQUARE(1+2)` = 5 | ProgramC topic 12 |
| **21.x: standard library** | 21.3 no `malloc`/`free` · 21.6 no `<stdio.h>` I/O in production · 21.8 no `abort`/`exit`/`getenv`/`system` | Non-deterministic or implementation-defined behaviour | 21.3/21.6 in both files: see deviations |
| **22.x: resources** | 22.1 release every resource · 22.2 free only what was allocated · 22.6 don't use a closed `FILE*` | Leaks, double free | `fopen` without `fclose` |

## Real tool output on [`noncompliant.c`](examples-c/analysis/noncompliant.c)

`cppcheck --addon=misra --enable=style,warning -q analysis/noncompliant.c` (cppcheck 2.22) reported, by rule:

| Rule | Count | Rule | Count | Rule | Count |
|---|---|---|---|---|---|
| 7.1 | 1 | 12.1 | 1 | 16.6 | 1 |
| 8.4 | 13 | 13.4 | 1 | 17.2 | 1 |
| 8.7 | 2 | 14.4 | 1 | 17.7 | 5 |
| 10.4 | 1 | 15.5 | 2 | 17.8 | 2 |
| 11.5 | 2 | 16.3 | 1 | 21.3 | 3 |
| 16.4 | 1 | 21.6 | 4 | | |

It also reported bug-level findings: **use after free** (line 54), **possible NULL dereference** after `malloc` (line 45), an **always-true** `if (a = 5)`, an **ignored `fopen`** (leak) and **unreachable code**.

## Deviations

The compliant demo still gets **21.6** (it prints with `printf`), **21.3** (one `calloc` example) and **8.9** findings. That is normal: a PC demo needs `stdio`. In a real project you record them:

| ID | Rule | Category | Location | Justification | Risk control | Approved |
|---|---|---|---|---|---|---|
| DEV-001 | 21.6 | Required | `examples-c/src/*.c` | Console output is the purpose of the demo; target ECU builds use a logging HAL instead | No `stdio` in target build (link check) | *name, date* |
| DEV-002 | 21.3, Dir 4.12 | Required | `compliant.c: make_buffer` | Shows CERT MEM35-C size checking; target code uses the static pool | Allocation only at start-up in target code | *name, date* |

Rules: never deviate from **Mandatory** rules; keep deviations few, specific (file + line or function) and reviewed; prefer a *deviation permit* (a pre-approved pattern) for repeated cases.
