# Tools for checking coding rules

[← Coding Rules](README.md)

| Tool | MISRA C | MISRA C++ / AUTOSAR | CERT | Cost | Notes |
|---|---|---|---|---|---|
| **cppcheck** + `misra.py` add-on | ✅ most decidable rules (rule IDs; texts need your licensed file) | ❌ (Cppcheck Premium only) | partial (`--addon=cert`) | Free | `pip install cppcheck` gives a ready binary on Windows/Linux |
| **clang-tidy** | — | partial via `cppcoreguidelines-*` | ✅ `cert-*` aliases | Free | Ships with LLVM and with Visual Studio (Clang tools) |
| **Visual Studio Code Analysis** (`/analyze`) | — | C++ Core Guidelines rule sets | partial (SAL, C6xxx/C26xxx warnings) | Included | Analyze → Run Code Analysis |
| GCC / Clang warnings | partial | partial | partial | Free | `-Wall -Wextra -Wconversion -Wshadow -Wformat=2 -Wnull-dereference` + sanitizers |
| Cppcheck Premium, **Helix QAC**, **Polyspace**, **PC-lint Plus**, **Coverity**, **Parasoft C/C++test**, **LDRA**, **Klocwork**, **SonarQube** | ✅ certified sets | ✅ | ✅ | Commercial | Used for ISO 26262 / 21434 evidence (tool qualification kits) |

## cppcheck with the MISRA add-on

```bash
pip install cppcheck                         # or the installer from cppcheck.sourceforge.io
cppcheck --addon=misra --enable=style,warning -q analysis/noncompliant.c
# with your licensed rule texts (one-line headlines from the MISRA PDF, in the add-on's text format):
cppcheck --addon=misra --rule-texts=misra_c_2012_headlines.txt ...
# whole project, with a compile database from CMake:
cmake -S . -B build -DCMAKE_EXPORT_COMPILE_COMMANDS=ON
cppcheck --project=build/compile_commands.json --addon=misra --enable=all --inline-suppr
```
Suppress a reviewed deviation in the code: `// cppcheck-suppress misra-c2012-21.6`. Record it in the deviation log as well.

## clang-tidy with CERT checks

```bash
clang-tidy analysis/noncompliant.c   -checks='-*,cert-*,bugprone-*,clang-analyzer-*' -- -std=c11
clang-tidy analysis/noncompliant.cpp -checks='-*,cert-*,cppcoreguidelines-*,modernize-use-override,bugprone-*,clang-analyzer-*' -- -std=c++17
```
Put the check list in a `.clang-tidy` file at the project root to apply it everywhere (VS Code and Visual Studio pick it up).

## Visual Studio Code Analysis

1. Project → Properties → **Code Analysis** → Enable Code Analysis on Build = Yes.
2. Rule set: *Microsoft Native Recommended Rules*, plus the **C++ Core Check** rule sets for C++.
3. Clang-Tidy tab: enable **Clang-Tidy** and set checks to `cert-*,bugprone-*`.
4. Build: the warnings show in the Error List (C6xxx = MSVC analyzer, `clang-tidy` = clang-tidy).

## Compiler flags that catch rule violations early

| Purpose | GCC / Clang | MSVC |
|---|---|---|
| Warnings | `-Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion -Wshadow -Wformat=2 -Wcast-qual -Wnull-dereference` | `/W4 /permissive- /sdl` |
| Treat warnings as errors | `-Werror` | `/WX` |
| Run-time checks (tests) | `-fsanitize=address,undefined` (and `thread`) | `/fsanitize=address`, `/RTC1` (Debug) |
| Hardening (release) | `-fstack-protector-strong -D_FORTIFY_SOURCE=2 -fPIE -pie -Wl,-z,relro,-z,now` | `/GS /guard:cf /DYNAMICBASE /HIGHENTROPYVA` |

## In CI

Run cppcheck + clang-tidy on every push and fail the build on new findings. Keep a **baseline** of accepted deviations, so only new violations break the build.
