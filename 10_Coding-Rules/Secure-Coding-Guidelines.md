# Secure coding guidelines for embedded C/C++

[← Coding Rules](README.md) · Compare the standards: [MISRA vs CERT vs secure coding guidelines](MISRA-vs-CERT-vs-Secure-Coding.md)

> [!WARNING]
> **Heads-up: how this content was made.** This page was put together from **publicly available documents** (SEI CERT wiki, MITRE CWE, NIST SSDF, OWASP, compiler documentation) **with the help of Claude (Anthropic's AI assistant)**. MISRA rule texts are copyrighted, so only rule **numbers and topics** are referenced and all explanations are in our own words. Check the original sources before using this as a formal project guideline.

A **secure coding guideline** is the project's own rulebook: *"in this product, code that touches untrusted data, keys or the boot chain must follow these rules"*. It usually **reuses** MISRA and CERT, adds rules for crypto, secrets, firmware and the platform, and says how the rules are enforced (tools, review, CI). ISO/SAE 21434 and NIST SSDF (practice **PW.5**, "create source code by adhering to secure coding practices") both expect such a guideline to exist and to be followed.

The rules below are written for **automotive / embedded C and C++** (ECU firmware, HSM/SHE code, bootloaders, QNX/Linux services). Each rule has an ID you can quote in reviews, a reason, and links to **CWE** (the weakness) and **CERT** (the matching rule). MISRA C:2012/2023/2025 numbers are given where a MISRA rule covers the same idea.

---

## 1. Principles (the "why" behind every rule)

| # | Principle | In practice |
|---|---|---|
| P1 | **Never trust input** | Everything from CAN/Ethernet, diagnostics (UDS), files, flash, shared memory, the other core and the user is hostile until validated |
| P2 | **Fail secure** | On error: stop, reject, keep the old firmware, keep the key locked; never "continue anyway" |
| P3 | **Least privilege** | Separate processes/partitions, drop rights early, MPU/MMU regions, TrustZone secure side only for what must be there |
| P4 | **Defence in depth** | Secure code **and** compiler hardening **and** MPU **and** secure boot; assume one layer fails |
| P5 | **Keep it simple and analysable** | Small functions, no clever tricks, so that static analysis and reviewers can prove properties (this is MISRA's main contribution to security) |
| P6 | **No undefined behaviour** | UB is where most memory-corruption exploits come from; the compiler may also delete your security checks |
| P7 | **Don't invent crypto** | Use reviewed libraries / the HSM; your job is to use them correctly |
| P8 | **Secrets have a lifecycle** | Generate, store, use, zeroise; never log, never hard-code, never leave in RAM longer than needed |

---

## 2. The rules

Legend: **Sev** = severity if broken (H high, M medium, L low). CERT IDs are from the free [SEI CERT C wiki](https://wiki.sei.cmu.edu/confluence/display/c). MISRA references are to rule numbers only.

### 2.1 Input validation and trust boundaries

| ID | Rule | Why | CWE | CERT | MISRA | Sev |
|---|---|---|---|---|---|---|
| SC-IN-01 | Validate **length, range, type and state** of every external value before use (CAN DLC, UDS length, TLV length, file sizes) | Attacker controls these fields | CWE-20, CWE-1284 | — | Dir 4.14 | H |
| SC-IN-02 | Check a length field against **both** the received size **and** the destination size | Classic "length in header > buffer" overflow | CWE-787, CWE-130 | ARR38-C | 21.17, 21.18 | H |
| SC-IN-03 | Validate at the **trust boundary** once, then pass a typed, validated struct inward | Avoids checks scattered (and forgotten) in many places | CWE-20 | — | — | M |
| SC-IN-04 | Reject on unknown/unsupported values (default case = error) | Unhandled states become bypasses | CWE-478 | MSC01-C | 16.4 | M |
| SC-IN-05 | Never use external data as a **format string** | `%n` writes memory, `%s` leaks it | CWE-134 | FIO30-C | 21.6 (no stdio in production) | H |
| SC-IN-06 | Don't build shell commands or paths from external data (`system()`, `popen()`); use exec with fixed args, canonicalise paths | Command injection, path traversal | CWE-78, CWE-22 | ENV33-C, FIO02-C | — | H |

### 2.2 Memory safety

| ID | Rule | Why | CWE | CERT | MISRA | Sev |
|---|---|---|---|---|---|---|
| SC-MEM-01 | Every array/pointer access is proven in bounds (index checked or loop bound derived from the array size) | Out-of-bounds write/read is the #1 embedded exploit class | CWE-787, CWE-125 | ARR30-C | 18.1 | H |
| SC-MEM-02 | Use bounded string functions and always terminate (`snprintf`, explicit length); ban `strcpy`, `strcat`, `sprintf`, `gets` | Buffer overflow | CWE-120, CWE-121 | STR31-C, STR32-C | 21.17 | H |
| SC-MEM-03 | Initialise every variable before use | Uninitialised stack can leak old keys and gives unpredictable control flow | CWE-457, CWE-908 | EXP33-C | 9.1 (mandatory) | H |
| SC-MEM-04 | No dynamic allocation after init in firmware; in services, check every allocation and free exactly once | Fragmentation DoS, use-after-free, double free | CWE-416, CWE-415, CWE-401 | MEM30-C, MEM31-C | 21.3, Dir 4.12 | H |
| SC-MEM-05 | Set pointers to `NULL` after free and check for `NULL` before use | Dangling pointer / null dereference | CWE-476, CWE-416 | EXP34-C, MEM01-C | — | M |
| SC-MEM-06 | Never return or store the address of a local (stack) object | Stack data is reused | CWE-562 | DCL30-C | 18.6 | H |
| SC-MEM-07 | In C++: RAII and smart pointers, `std::array`/`std::span` with checked access; no raw `new`/`delete` | Ownership bugs disappear by construction | CWE-401, CWE-416 | MEM51-CPP | MISRA C++:2023 resource rules | M |

### 2.3 Integers and arithmetic

| ID | Rule | Why | CWE | CERT | MISRA | Sev |
|---|---|---|---|---|---|---|
| SC-INT-01 | Check for **overflow/wrap before** arithmetic used for sizes, offsets, counters and allocations | `len + header` wraps to a small number → small buffer, big copy | CWE-190, CWE-680 | INT30-C, INT32-C | 10.x (essential types) | H |
| SC-INT-02 | Use fixed-width unsigned types (`uint32_t`, `size_t`) for sizes; never mix signed and unsigned in comparisons | Negative length passes `if (len < MAX)` | CWE-195, CWE-197 | INT31-C | 10.4, 10.3 | H |
| SC-INT-03 | Shift only by `0 .. width-1` and only unsigned values | UB, wrong masks in crypto code | CWE-1335 | INT34-C | 12.2 | M |
| SC-INT-04 | Check divisor ≠ 0 and the `INT_MIN / -1` case | Crash = DoS | CWE-369 | INT33-C | Dir 4.1 | M |
| SC-INT-05 | Monotonic counters (anti-replay, rollback, SecOC freshness) must never wrap silently: saturate or fail | Wrapped counter = replay accepted | CWE-190 | — | — | H |

### 2.4 Cryptography and secrets

| ID | Rule | Why | CWE | CERT | MISRA | Sev |
|---|---|---|---|---|---|---|
| SC-CRY-01 | Use only approved algorithms and the project crypto library / HSM API (AES-GCM/CMAC, SHA-2/3, ECDSA/EdDSA, ML-KEM/ML-DSA). No DES/3DES, MD5, SHA-1 for signatures, ECB | Weak or broken crypto (see [NIST page](../16_NIST-Cybersecurity/README.md)) | CWE-327, CWE-328 | — | — | H |
| SC-CRY-02 | Random numbers for keys, nonces, IVs, challenges come **only** from the TRNG/DRBG (HSM, `getrandom()`, STM32 RNG); never `rand()` | Predictable keys | CWE-338, CWE-330 | MSC30-C, MSC32-C | — | H |
| SC-CRY-03 | Compare MACs, tags, passwords and hashes in **constant time** | Timing side channel reveals the right tag byte by byte | CWE-208 | — | — | H |
| SC-CRY-04 | **Zeroise** keys and plaintext after use with a call the compiler can't remove (`memset_s`, `explicit_bzero`, `SecureZeroMemory`, volatile loop) | `memset` before `free`/return is often optimised away | CWE-14, CWE-226 | MSC06-C, MEM03-C | — | H |
| SC-CRY-05 | Never reuse a GCM/CCM nonce with the same key; never reuse an ECDSA `k` | Nonce reuse leaks the key or the authentication | CWE-323 | — | — | H |
| SC-CRY-06 | No hard-coded keys, passwords, certificates' private keys or backdoor accounts in source, config or images | Extracted from firmware dumps in minutes | CWE-798, CWE-321 | MSC41-C | — | H |
| SC-CRY-07 | Keys live in the HSM / secure element / TrustZone secure side; application code handles **key IDs**, not key bytes | Compromise of the app doesn't leak keys | CWE-522 | — | — | H |
| SC-CRY-08 | Verify signatures/MACs **before** parsing or acting on the data ("verify then parse"); check the **return value** of every crypto call | Parsing unauthenticated data first exposes the parser | CWE-347, CWE-252 | ERR33-C | 17.7 | H |
| SC-CRY-09 | Never log keys, seeds, tokens, PINs or full plaintext; mask identifiers (VIN, serial) where possible | Logs leave the device | CWE-532 | — | — | M |

### 2.5 Error handling and state

| ID | Rule | Why | CWE | CERT | MISRA | Sev |
|---|---|---|---|---|---|---|
| SC-ERR-01 | Check every return value and error code; if ignored on purpose, cast to `(void)` with a comment | Silent failure → insecure state | CWE-252, CWE-391 | ERR33-C | 17.7 | H |
| SC-ERR-02 | On a security check failure, **default to deny** and go to a defined safe state | "fail open" bypasses | CWE-636 | — | — | H |
| SC-ERR-03 | Use a single, reviewed exit path for clean-up (C: one `goto cleanup` pattern allowed by deviation, C++: RAII) | Leaked locks, keys left in RAM | CWE-404 | MEM12-C | 15.1 (advisory, deviate if needed) | M |
| SC-ERR-04 | Security decisions must not depend on a single bit/branch that a glitch can flip: use redundant checks, non-trivial success values (`0x5AA5A55A`, not `1`) and double reads | Fault injection on secure boot | CWE-1319, CWE-1332 | — | — | H (boot code) |
| SC-ERR-05 | Error messages to the outside reveal no internals (no addresses, key IDs, stack traces) | Information for the attacker | CWE-209 | — | — | M |

### 2.6 Concurrency and time

| ID | Rule | Why | CWE | CERT | MISRA | Sev |
|---|---|---|---|---|---|---|
| SC-CON-01 | Protect shared data with a lock/atomic; ISR-shared variables are `volatile` **and** accessed atomically | Data races corrupt state | CWE-362 | CON43-C | 22.x (C11 threads, from Amd 4 / C:2023) | H |
| SC-CON-02 | Avoid time-of-check / time-of-use: copy external data into private memory, then validate the copy (double-fetch) | TOCTOU on shared memory, files, DMA buffers | CWE-367 | FIO45-C | — | H |
| SC-CON-03 | Bound every loop and wait (timeouts, watchdog) | Infinite loop = DoS | CWE-835 | — | — | M |

### 2.7 Firmware, boot and platform

| ID | Rule | Why | CWE | CERT | MISRA | Sev |
|---|---|---|---|---|---|---|
| SC-FW-01 | Verify the **signature and version** of every image before executing it; reject rollback (anti-rollback counter) | Unsigned or old vulnerable firmware | CWE-347, CWE-1328 | — | — | H |
| SC-FW-02 | Debug interfaces (JTAG/SWD, UART shell, UDS developer sessions) disabled or authenticated in production builds; build flag checked in CI | Debug = full control | CWE-1191, CWE-489 | — | — | H |
| SC-FW-03 | Lock flash/OTP/MPU/SAU configuration as early as possible in boot | Later code can't undo protection | CWE-1233 | — | — | H |
| SC-FW-04 | No executable data: stack/heap non-executable (MPU XN, NX), code regions read-only | Turns overflows into code execution | CWE-119 (impact) | — | — | M |
| SC-FW-05 | Separate secure and non-secure code (TrustZone-M NSC veneers check every pointer from the non-secure side with `cmse_check_address_range`) | Confused-deputy attacks on the secure world | CWE-441 | — | — | H |

### 2.8 Language subset and build

| ID | Rule | Why | CWE | CERT | MISRA | Sev |
|---|---|---|---|---|---|---|
| SC-LANG-01 | Follow **MISRA C:2012 Amd 4 / C:2023 / C:2025** (or MISRA C++:2023) for all product code; security-critical code additionally follows the **CERT** rules in this guideline | One analysable subset + security rules | many | — | all | — |
| SC-LANG-02 | No undefined or unspecified behaviour; no compiler extensions without a deviation | Compiler may remove checks | CWE-758 | MSC15-C | 1.3 (required) | H |
| SC-LANG-03 | Compiler warnings are errors; build with hardening flags (table below) | Cheap, catches whole classes | — | — | Dir 2.1 | M |
| SC-LANG-04 | Static analysis (MISRA + CERT checkers) on every merge request; zero new unapproved findings | Rules without tools are not followed | — | — | — | M |
| SC-LANG-05 | Fuzz every parser that takes external input (libFuzzer/AFL++ on the host build) | Finds what rules miss | CWE-20 | — | — | M |
| SC-LANG-06 | New components: prefer a memory-safe language (Rust, e.g. Ferrocene-qualified) where the toolchain allows | Removes memory-safety classes entirely | — | — | — | — |

---

## 3. Compiler and linker hardening

| Flag (GCC/Clang) | Protects against | Notes |
|---|---|---|
| `-Wall -Wextra -Werror -Wconversion -Wsign-conversion -Wformat=2 -Wformat-security` | Many CWE-190/134/197 bugs at compile time | Start here |
| `-D_FORTIFY_SOURCE=3 -O2` | Buffer overflows in libc calls | Linux/glibc; needs optimisation |
| `-fstack-protector-strong` | Stack buffer overflow | Also on bare metal if you provide `__stack_chk_fail` |
| `-fstack-clash-protection` | Stack clash | Linux |
| `-ftrivial-auto-var-init=zero` | Uninitialised stack | GCC 12+ / Clang |
| `-fPIE -pie -Wl,-z,relro,-z,now -Wl,-z,noexecstack` | Code reuse, GOT overwrite | Linux/QNX userspace |
| `-mbranch-protection=standard` | ROP/JOP (Armv8.3 PAC + BTI) | AArch64 (Pi 4 has no PAC; QCS6490 cores do support it) |
| `-mcmse` | TrustZone-M secure gateway | STM32U5 secure project |
| `-fsanitize=address,undefined` | Finds bugs in **host tests** | Not for production firmware |
| MSVC: `/W4 /WX /sdl /GS /guard:cf /analyze` | Same ideas on Windows | See [Tools](Tools.md) |

---

## 4. Bad vs good: three small examples

**Length from the network (SC-IN-02, SC-INT-01):**

```c
/* BAD: trusts msg->len, and len + 4 can wrap */
memcpy(buf, msg->data, msg->len + 4u);

/* GOOD */
if ((msg->len > rx_size) || (msg->len > (sizeof buf - 4u))) {
    return ERR_LENGTH;                       /* fail secure */
}
(void)memcpy(buf, msg->data, (size_t)msg->len + 4u);
```

**MAC comparison (SC-CRY-03):**

```c
/* BAD: returns early at the first wrong byte -> timing leak */
if (memcmp(tag, expected, 16) == 0) { accept(); }

/* GOOD: constant-time */
static int ct_equal(const uint8_t *a, const uint8_t *b, size_t n)
{
    uint8_t diff = 0u;
    for (size_t i = 0u; i < n; i++) { diff |= (uint8_t)(a[i] ^ b[i]); }
    return (int)(diff == 0u);
}
```

**Key clean-up (SC-CRY-04):**

```c
/* BAD: compiler may drop this memset because key is not read again */
memset(key, 0, sizeof key);

/* GOOD */
static void secure_zero(void *p, size_t n)
{
    volatile uint8_t *v = (volatile uint8_t *)p;
    while (n-- > 0u) { *v++ = 0u; }
}
secure_zero(key, sizeof key);   /* or explicit_bzero / memset_s / SecureZeroMemory */
```

More compliant/non-compliant pairs you can build and analyse are in [`examples-c/`](examples-c/) and [`08_ProgramC/src/19_secure_coding.c`](../08_ProgramC/src/19_secure_coding.c).

---

## 5. Code review checklist (print this)

| # | Ask | Rules |
|---|---|---|
| 1 | Where does untrusted data enter this change? Is it validated once, at the boundary? | SC-IN-01..03 |
| 2 | Every `memcpy`/index/loop: is the bound proven from the **destination** size? | SC-MEM-01/02, SC-IN-02 |
| 3 | Any size arithmetic that could wrap or go negative? | SC-INT-01/02 |
| 4 | Every return value checked; failures go to a safe state? | SC-ERR-01/02 |
| 5 | Any key, nonce, random number? From the right source, zeroised, never logged? | SC-CRY-02/04/09 |
| 6 | Any comparison of secret data? Constant time? | SC-CRY-03 |
| 7 | Any signature check? Done before parsing, with anti-rollback? | SC-CRY-08, SC-FW-01 |
| 8 | Shared data, ISRs, DMA, shared memory: races or double fetch? | SC-CON-01/02 |
| 9 | Debug paths, test hooks, hard-coded credentials left in? | SC-FW-02, SC-CRY-06 |
| 10 | Static analysis clean, deviations recorded and approved? | SC-LANG-01..04 |

---

## 6. How to turn this into a project guideline

1. **Scope**: which components are security-relevant (from the TARA in ISO/SAE 21434). They get the full rule set; others get MISRA only.
2. **Baseline**: choose versions (e.g. MISRA C:2023 + CERT C rules at Level L1/L2 + this page's SC-CRY/SC-FW rules).
3. **Tailor**: mark each rule *mandatory / required / advisory* for your project and name the tool that checks it, or "review" if no tool can.
4. **Deviation process**: reuse the [MISRA deviation template](MISRA-C.md#deviations) for SC rules too.
5. **Train and measure**: onboarding with the checklist; track findings per KLOC and time-to-fix per release.
6. **Keep it alive**: review yearly against the CWE Top 25, new CERT entries and new MISRA versions.

---

## References

- SEI CERT C Coding Standard: https://wiki.sei.cmu.edu/confluence/display/c · CERT C++: https://wiki.sei.cmu.edu/confluence/display/cplusplus
- MITRE CWE and the CWE Top 25 (2025 list): https://cwe.mitre.org/top25/
- NIST SP 800-218 (SSDF), practice PW.5: https://csrc.nist.gov/pubs/sp/800/218/final
- OWASP Secure Coding Practices quick reference: https://owasp.org/www-project-secure-coding-practices-quick-reference-guide/
- OpenSSF Compiler Options Hardening Guide for C and C++: https://best.openssf.org/Compiler-Hardening-Guides/Compiler-Options-Hardening-Guide-for-C-and-C++
- MISRA publications (rule texts are paid; numbers/topics only here): https://misra.org.uk/publications
- ISO/IEC TS 17961 (C secure coding rules), ISO/SAE 21434 (road vehicles cybersecurity engineering)
