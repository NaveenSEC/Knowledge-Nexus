# Coding Rules: MISRA and CERT for C and C++

> [!WARNING]
> **Heads-up: how this content was made.** The information here is gathered from **publicly available documents**: vendor and standards documentation, open-source projects and papers, linked in each page's references. It was researched and written **with the help of Claude**, Anthropic's AI assistant. It can contain mistakes or be out of date, so check the linked original sources before you rely on it, especially for hardware steps marked ⛔ and for security decisions.

Secure and safety-critical embedded code (automotive ECUs, HSM firmware, bootloaders, QNX/Linux services) is written against **coding standards**. They ban the parts of C/C++ that cause undefined behaviour, hidden bugs and vulnerabilities. This section explains the main standards, shows **compliant vs non-compliant code you can build**, and runs **real analysis tools** on it.

| Page | Contents |
|---|---|
| [MISRA C](MISRA-C.md) | MISRA C:2012/2023: categories, directives, the rule groups you meet daily, deviations |
| [CERT C](CERT-C.md) | SEI CERT C: rule IDs, risk levels, the most important rules with fixes |
| [C++ rules](CPP-Rules.md) | MISRA C++:2023, AUTOSAR C++14, SEI CERT C++, C++ Core Guidelines |
| [Secure coding guidelines](Secure-Coding-Guidelines.md) | Project-style secure coding rules (input, memory, integers, crypto/secrets, errors, concurrency, firmware/boot), hardening flags, review checklist |
| [MISRA vs CERT vs secure coding](MISRA-vs-CERT-vs-Secure-Coding.md) | How the three differ: side-by-side table, same bug through three lenses, overlap map, which to use |
| [Tools](Tools.md) | cppcheck (MISRA add-on), clang-tidy (CERT), Visual Studio Code Analysis, GCC/Clang flags, commercial checkers, CI |
| [examples-c/](examples-c/) | C: [`analysis/noncompliant.c`](examples-c/analysis/noncompliant.c) (for the tools) and [`src/compliant.c`](examples-c/src/compliant.c) (runnable, self-checking) |
| [examples-cpp/](examples-cpp/) | C++: [`analysis/noncompliant.cpp`](examples-cpp/analysis/noncompliant.cpp) and [`src/compliant.cpp`](examples-cpp/src/compliant.cpp) |

## The standards at a glance

| Standard | Owner | Language | Goal | Typical users | Licence |
|---|---|---|---|---|---|
| **MISRA C:2012** (+ Amendments 1–4) / **MISRA C:2023** / **C:2025** (current) | MISRA consortium (UK) | C90/C99/C11/C17 | **Safety**: predictable, analysable code | Automotive (ISO 26262), rail, medical, aerospace | Paid PDF (low cost); rule numbers and headlines are public |
| **MISRA C++:2023** | MISRA | C++17 | Safety; merges AUTOSAR C++14 | New automotive C++ projects | Paid PDF |
| **AUTOSAR C++14** | AUTOSAR | C++14 | Safety + security for Adaptive AUTOSAR | Adaptive platform ECUs | Free PDF (superseded by MISRA C++:2023) |
| **SEI CERT C / CERT C++** | Carnegie Mellon SEI | C11 / C++14 | **Security**: prevent exploitable bugs | Any security-relevant code, ISO/SAE 21434 evidence | Free online wiki |
| **CWE** | MITRE | any | Catalogue of weakness types (CWE-787 out-of-bounds write ...) | Vulnerability reporting, "CWE Top 25" | Free |
| **C++ Core Guidelines** | Stroustrup, Sutter | modern C++ | Good modern style | General C++ | Free |

**MISRA vs CERT in one sentence:** MISRA restricts the language so that code is *predictable and checkable* (safety), and CERT targets the specific mistakes attackers *exploit* (security). Automotive projects usually apply **MISRA for everything plus CERT for the security-relevant parts**. ISO/SAE 21434 asks for secure coding guidelines, and ISO 26262-6 asks for a language subset.

## How a rule is applied in a real project

```
coding standard ──► tool configuration ──► static analysis in CI ──► findings
                                                                      │
                     ┌────────────────────────────────────────────────┤
                     ▼                                                ▼
              fix the code                          deviation record (rule, location,
                                                     reason, risk, approval)
                     └──────────────► compliance report for the safety/security case
```

1. **Pick the standard and version** (e.g. MISRA C:2012 Amd 4 + CERT C) and write it in the project's coding guideline.
2. **Classify rules**: MISRA has *Mandatory* (no deviation), *Required* (deviation with approval) and *Advisory*.
3. **Configure the checker** (cppcheck, Polyspace, Helix QAC, PC-lint, Coverity, Parasoft, LDRA ...) and run it on every commit.
4. **Fix** or **deviate**: an approved, documented exception. See the [deviation template](MISRA-C.md#deviations).
5. **Report** a compliance matrix ("guideline compliance summary") for the release.

## Try it

```bash
# Linux / Pi / WSL (pip install cppcheck  gives cppcheck with the MISRA add-on)
cd 10_Coding-Rules/examples-c
cppcheck --addon=misra --enable=style,warning -q analysis/noncompliant.c        # rule IDs per line
clang-tidy analysis/noncompliant.c -checks='-*,cert-*,bugprone-*' -- -std=c11   # CERT findings
cmake -S . -B build && cmake --build build && ./build/CodingRulesC              # compliant versions, self-checked
```
In Visual Studio: open `Knowledge-Nexus.sln`, set **CodingRulesC** or **CodingRulesCpp** as the startup project, Ctrl+F5. For MSVC's own analysis use **Analyze → Run Code Analysis** ([Tools](Tools.md#visual-studio-code-analysis)).

## Learning order

1. Read [CERT C](CERT-C.md) first: every rule is a real bug class you already met in [ProgramC topic 19](../08_ProgramC/src/19_secure_coding.c).
2. Then [MISRA C](MISRA-C.md): the *why* behind restrictions like "no recursion" and "no dynamic memory".
3. Run the tools on your own code from ProgramC. Fix one rule group at a time.
4. Move to [C++ rules](CPP-Rules.md) once you are comfortable with ProgramC++ topics 03–13.
