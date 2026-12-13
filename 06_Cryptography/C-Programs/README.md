# Crypto APIs in C (Visual Studio)

[← Cryptography](../README.md) · [C++ version](../CPP-Programs/)

A Visual Studio console project in plain C. It shows every main category of crypto API, **one source file per category**, using **Windows CNG** (`bcrypt.h`). CNG ships with Windows, so there is nothing to download: no OpenSSL, no vcpkg.

Every check uses an official known-answer test vector (FIPS, RFC) or a pass/fail property (a tampered message must be rejected). The program prints PASS / FAIL / SKIP and exits with the number of failures.

## Files by API category

| File | Category | APIs and what is checked |
|---|---|---|
| [`src/rng.c`](src/rng.c) | Random numbers | `BCryptGenRandom`: two outputs differ, bit balance |
| [`src/hash.c`](src/hash.c) | Hash | SHA-256 / SHA-384 / SHA-512 FIPS 180-4 "abc" vectors, avalanche |
| [`src/hmac.c`](src/hmac.c) | MAC (hash-based) | HMAC-SHA256, RFC 4231 test case 2; constant-time compare |
| [`src/symmetric.c`](src/symmetric.c) | Symmetric cipher | AES-128 ECB FIPS-197 vector + ECB pattern leak; AES-256-CBC with padding; **AES-256-GCM** round trip, flipped bit and changed header rejected |
| [`src/cmac.c`](src/cmac.c) | MAC (cipher-based) | AES-CMAC, RFC 4493 example 2; 24-bit truncation as in SecOC (used by SHE, SecOC) |
| [`src/kdf.c`](src/kdf.c) | Key derivation | `BCryptDeriveKeyPBKDF2` (known answer), HKDF-SHA256 built from HMAC (RFC 5869 test 1) |
| [`src/rsa.c`](src/rsa.c) | Asymmetric: RSA | RSA-3072 key generation, OAEP encrypt/decrypt (randomised), PSS sign/verify, altered message rejected |
| [`src/ecc.c`](src/ecc.c) | Asymmetric: ECC | ECDSA P-256 challenge–response (the UDS 0x29 idea) + replay rejected; ECDH P-256; X25519 |
| [`src/common.c`](src/common.c), [`include/common.h`](include/common.h) | Shared | Reporter, hex helpers, `CHECK()` macro for `NTSTATUS` errors |
| [`src/main.c`](src/main.c) | Runner | Runs all categories, or the ones you name |

## Build and run in Visual Studio

Requirements: Visual Studio 2026 (version 18.x, Community is fine; projects use the **v145** toolset) with the **Desktop development with C++** workload, on Windows 10 or 11.

1. In VS Code or Explorer, open `Knowledge-Nexus\06_Cryptography\C-Programs`.
2. Double-click **`CryptoC.sln`**. Visual Studio opens the solution. If it asks to retarget the SDK or toolset (for example on an older Visual Studio), click **OK**.
3. Choose **Debug** or **Release** and **x64** in the toolbar.
4. **Build → Build Solution** (`Ctrl+Shift+B`).
5. **Debug → Start Without Debugging** (`Ctrl+F5`). You should see:

```
==== Hash: SHA-256 / SHA-384 / SHA-512 ====
    SHA-256       ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad (32 bytes)
  [PASS] SHA-256                                known answer for "abc"
...
==== Summary: 26 passed, 0 failed, 0 skipped ====
```

To run only some categories, open **Project → Properties → Debugging → Command Arguments** and enter, for example, `hash ecc`, or run `bin\x64\Debug\CryptoC.exe hash ecc` from a terminal. Use `list` to see the category names.

### Other ways to build

- **Open as a folder (CMake):** Visual Studio → File → Open → Folder → `C-Programs`. It reads `CMakeLists.txt` automatically.
- **Developer Command Prompt:** `msbuild CryptoC.sln /p:Configuration=Release /p:Platform=x64`
- **CMake from a terminal:** `cmake -S . -B build && cmake --build build --config Release`

## Notes

- **SKIP** means your Windows version doesn't have that algorithm (for example X25519 needs Windows 10). It is not an error.
- RSA-3072 key generation takes a second or two; that's normal.
- Learning code, not a production library: keys are generated in memory and never stored. For real keys use a hardware-backed key store (TPM through the Microsoft Platform Crypto Provider, or an HSM).
- The same algorithms in Python, with attack demos: [Python labs](../labs/).
