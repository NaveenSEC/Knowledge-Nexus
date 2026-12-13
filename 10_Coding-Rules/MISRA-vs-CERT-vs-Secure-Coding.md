# MISRA vs CERT vs secure coding guidelines: how they differ

[← Coding Rules](README.md) · Related: [MISRA C](MISRA-C.md) · [CERT C](CERT-C.md) · [C++ rules](CPP-Rules.md) · [Secure coding guidelines](Secure-Coding-Guidelines.md)

> [!WARNING]
> **Heads-up: how this content was made.** This page was put together from **publicly available documents** (MISRA's public publication list and vendor summaries, the SEI CERT wiki, MITRE CWE, NIST SSDF, OWASP) **with the help of Claude (Anthropic's AI assistant)**. MISRA rule texts are copyrighted: only numbers and topics are mentioned, in our own words. Versions checked on 13 Dec 2026.

People often say "MISRA", "CERT" and "secure coding" as if they were the same thing. They are three **different kinds** of document that work together:

| | One-line answer |
|---|---|
| **MISRA** | *"Use only this safe, predictable subset of C/C++."* A **language subset for safety** (that also helps security). |
| **CERT** | *"Don't make these specific mistakes that attackers exploit."* A **catalogue of security rules** for C, C++, Java … |
| **Secure coding guidelines** | *"In **our** product, this is how we write secure code, and how we check it."* A **project/company policy** that reuses MISRA and CERT and adds crypto, secrets, firmware and process rules. |

```
           Secure coding guideline (your project's policy)
  ┌──────────────────────────────────────────────────────────────┐
  │  scope · tailoring · deviations · tools · review · training  │
  │  ┌──────────────┐  ┌──────────────┐  ┌────────────────────┐  │
  │  │    MISRA     │  │     CERT     │  │ own rules: crypto, │  │
  │  │ safe subset  │◄►│ anti-exploit │  │ secrets, boot, HSM,│  │
  │  │ (safety)     │  │ (security)   │  │ TrustZone, logging │  │
  │  └──────────────┘  └──────────────┘  └────────────────────┘  │
  │           all mapped to  CWE  (the common weakness names)    │
  └──────────────────────────────────────────────────────────────┘
```

---

## 1. Side-by-side comparison

| Aspect | MISRA C / C++ | SEI CERT C / C++ | Secure coding guidelines |
|---|---|---|---|
| **What it is** | Coding standard defining a language subset | Coding standard of security rules and recommendations | A policy document; may be company, project or generic (OWASP, NIST SSDF practice PW.5) |
| **Owner** | MISRA Consortium (UK, automotive origin) | Software Engineering Institute, Carnegie Mellon University | Your organisation (or OWASP / OpenSSF for generic ones) |
| **Main goal** | **Safety**: predictable, analysable, portable code | **Security**: prevent exploitable vulnerabilities | Security of **this product**, end to end |
| **Philosophy** | *Restrict*: forbid risky features even if correct use is possible (e.g. dynamic memory, `goto`, unions for type punning) | *Target*: forbid the incorrect use; correct use of a feature is fine | *Risk-based*: rules chosen from the threat analysis (TARA) |
| **Languages** | C (MISRA C:2012 → C:2023 → **C:2025**), C++ (**MISRA C++:2023**, which absorbed AUTOSAR C++14) | C, C++, Java, Perl, Android | Any; usually C/C++ plus scripts, Rust, Python tooling |
| **Current versions** | MISRA C:2025 (March 2025, about 224 guidelines), MISRA C++:2023 | CERT C (2016 edition, wiki continuously updated), CERT C++ (2016 edition + wiki) | Your version (should be reviewed yearly) |
| **Structure** | Directives + Rules; **Mandatory / Required / Advisory**; Decidable / Undecidable | **Rules** (must) + **Recommendations** (should); risk = severity × likelihood × remediation cost → **Level L1/L2/L3** | Your IDs (e.g. `SC-CRY-03`), mapped to MISRA/CERT/CWE |
| **Typical rule** | "Don't use dynamic memory" (Rule 21.3), don't silently ignore a function's return value (Rule 17.7) | "Guarantee storage for strings has room for the data and the null terminator" (STR31-C), "Don't use `rand()`" (MSC30-C) | "Compare MACs in constant time", "keys only via HSM key IDs", "verify signature before parsing" |
| **Covers crypto use?** | No | Very little (random numbers, sensitive data) | **Yes**: algorithms, RNG, nonces, key storage, zeroisation |
| **Covers process?** | Yes: compliance, deviations, MISRA Compliance:2020 | Limited (risk assessment per rule) | **Yes**: scope, tailoring, tools, review, training, metrics |
| **Deviations** | Formal: deviation record + approval; Mandatory rules can't be deviated | No formal process; you document why a rule doesn't apply | Defined by you (usually reuse MISRA's process) |
| **Tool checkable** | Mostly (that's a design goal) | Many rules; some need deep analysis | Partly; crypto and design rules need review |
| **Cost / access** | Paid PDF (cheap); rule numbers + headlines public | Free online | Free (OWASP/OpenSSF) or internal |
| **Required by** | ISO 26262-6 (asks for a language subset / coding guidelines; MISRA is the usual answer), DO-178C projects, IEC 61508 | Not mandated by name; used as evidence for ISO/SAE 21434, IEC 62443-4-1, ISO/IEC TS 17961 (CERT-derived) | ISO/SAE 21434 (secure coding / design guidelines), IEC 62443-4-1 (SI-1, secure coding standards), NIST SSDF PW.5, EU CRA expectations |
| **Strength** | Very consistent, tool-friendly, industry standard in automotive | Each rule tied to real vulnerabilities, clear examples, free | Fits *your* threats, adds what both standards miss |
| **Weakness** | Many style-like rules with little security value; can feel restrictive; doesn't cover crypto or design | Less complete as a *subset*; some rules are hard to check; no formal compliance model | Only as good as the people who write and enforce it |

---

## 2. Same bug, three lenses

| Bug | MISRA says | CERT says | Secure coding guideline says |
|---|---|---|---|
| `memcpy(buf, msg, msg_len)` with length from CAN | Rules on bounds for `<string.h>` functions (21.17/21.18) and on validating external values (Dir 4.14) | ARR38-C: library functions must not form invalid pointers; CWE-787 | SC-IN-02: check length against received **and** destination size at the trust boundary; fuzz the parser |
| `len + 4` wraps | Essential-type rules (10.x) make the arithmetic visible | INT30-C: unsigned operations must not wrap | SC-INT-01: check before arithmetic; counters saturate (SC-INT-05) |
| `if (memcmp(mac, exp, 16) == 0)` | Fine (nothing forbids it) | Not covered | SC-CRY-03: constant-time compare (CWE-208) |
| Key cleared with `memset` before return | Fine | MSC06-C (recommendation): beware optimisations removing code | SC-CRY-04: use a non-removable zeroise (CWE-14) |
| `srand(time(NULL)); nonce = rand();` | Not covered (rand is allowed; stdlib rules are about other functions) | MSC30-C / MSC32-C | SC-CRY-02: only TRNG/DRBG |
| Uninitialised local read | Rule 9.1 (Mandatory) | EXP33-C | SC-MEM-03 + `-ftrivial-auto-var-init=zero` |
| Ignored return of `HSM_Verify()` | Rule 17.7 | ERR33-C | SC-CRY-08: verify before parse, failure = deny |
| `goto` used for clean-up | Rule 15.1 is advisory (and 15.2/15.3 restrict it) | MEM12-C *recommends* goto-chain clean-up | Allowed by approved deviation for single clean-up exit |
| Debug UART shell in release | Not covered | Not covered | SC-FW-02: build flag checked in CI |
| Secure boot `if (ok == 1)` glitchable | Not covered | Not covered | SC-ERR-04: redundant checks, non-trivial constants |

**Takeaway:** MISRA and CERT overlap a lot on memory and integer bugs (and MISRA publishes addenda mapping its coverage to CERT C and to memory-safety CWEs). Neither covers **crypto usage, key handling, fault injection or product-specific debug/boot rules**. That gap is exactly why a project needs its own secure coding guideline.

---

## 3. Where they overlap and where they differ

| Area | MISRA | CERT | Own guideline |
|---|---|---|---|
| Undefined behaviour | ✅ strong (core goal) | ✅ strong | reference both |
| Memory bounds | ✅ | ✅ | ✅ + fuzzing |
| Integer overflow / conversions | ✅ (essential type model) | ✅ | ✅ |
| Dynamic memory | ❌ banned (Rule 21.3, Dir 4.12) | ✅ allowed, used correctly | decide per component |
| Format strings / stdio | stdio banned in production (21.6) | FIO30-C | ✅ |
| Concurrency | ✅ since MISRA C:2012 Amd 4 / C:2023 (C11 threads, atomics) | ✅ CON rules | ✅ + ISR/DMA/double-fetch |
| Input validation | Dir 4.14 (from the 2016 security amendment) | spread over many rules | ✅ central (trust boundaries) |
| Error handling | Rule 17.7, Dir 4.7 | ERR rules | ✅ fail-secure |
| Style / readability | ✅ many rules | few | optional |
| Cryptography | ❌ | ⚠ minimal | ✅ |
| Secrets / keys / logging | ❌ | ⚠ MSC41-C, MEM03-C | ✅ |
| Fault injection / glitching | ❌ | ❌ | ✅ |
| Boot / debug / TrustZone | ❌ | ❌ | ✅ |
| Process (tools, review, metrics) | ✅ compliance & deviations | ⚠ | ✅ |

---

## 4. Related documents you'll meet

| Document | What it is | Relation |
|---|---|---|
| **CWE** (MITRE) | Dictionary of weakness types; yearly **CWE Top 25** | The common language: MISRA, CERT and your guideline all map to CWE IDs |
| **ISO/IEC TS 17961** | ISO technical specification "C secure coding rules" | Derived from CERT C, written for analyser vendors |
| **AUTOSAR C++14** | C++ guidelines for Adaptive AUTOSAR | Merged into **MISRA C++:2023** |
| **C++ Core Guidelines** | Modern C++ best practice | Style + safety; not a certification standard |
| **OWASP Secure Coding Practices** | Short language-independent checklist | Good for web/back-end and tooling around the ECU |
| **OpenSSF Compiler Hardening Guide** | Recommended compiler/linker flags | Complements any coding standard |
| **NIST SP 800-218 (SSDF)** | Secure development framework | PW.5 says "follow secure coding practices"; doesn't define them |
| **ISO/SAE 21434**, **UN R155** | Vehicle cybersecurity engineering / regulation | Require you to *have and apply* secure coding guidelines, not a specific standard |
| **IEC 62443-4-1** | Industrial secure development lifecycle | Requires secure coding standards (practice SI-1) |

---

## 5. Which should I use?

| Situation | Recommended combination |
|---|---|
| Safety-related automotive ECU (ISO 26262) | MISRA C:2023/2025 or MISRA C++:2023 for all code |
| Same ECU with security requirements (ISO/SAE 21434) | MISRA everywhere **+** CERT L1/L2 rules for security-relevant parts **+** your own guideline for crypto, keys, boot, debug |
| HSM firmware, bootloader, SHE/key manager | All three, strictest level; add fault-injection rules and constant-time review |
| Linux/QNX service on a gateway | CERT C/C++ + secure coding guideline + compiler hardening; MISRA optional (often too restrictive for POSIX code) |
| Research / PhD prototype (e.g. multi-agent lab code) | CERT-inspired guideline + sanitizers + fuzzing; MISRA not needed |
| New component where possible | Consider Rust (memory safe by design) + the guideline's crypto/secret/boot rules, which still apply |

**Practical order for learning:** read the [CERT C top rules](CERT-C.md) first (they explain *why* bugs are dangerous), then [MISRA C](MISRA-C.md) (how industry enforces a subset), then write and apply a [secure coding guideline](Secure-Coding-Guidelines.md) for your own lab code. Run both checkers from [Tools](Tools.md) on [`examples-c/analysis/noncompliant.c`](examples-c/analysis/noncompliant.c) to see the difference in what each one flags.

---

## References

- MISRA publications and addenda: https://misra.org.uk/publications
- MISRA C:2025 overview (vendor summaries): https://www.perforce.com/blog/sca/misra-c-2025 · https://ldra.com/MISRA
- SEI CERT C: https://wiki.sei.cmu.edu/confluence/display/c · CERT C++: https://wiki.sei.cmu.edu/confluence/display/cplusplus
- CWE Top 25 (2025): https://cwe.mitre.org/top25/
- NIST SP 800-218 SSDF: https://csrc.nist.gov/pubs/sp/800/218/final
- OWASP Secure Coding Practices: https://owasp.org/www-project-secure-coding-practices-quick-reference-guide/
- OpenSSF Compiler Options Hardening Guide: https://best.openssf.org/Compiler-Hardening-Guides/Compiler-Options-Hardening-Guide-for-C-and-C++
