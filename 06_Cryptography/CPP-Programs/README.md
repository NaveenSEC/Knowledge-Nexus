# Crypto APIs in C++ (Visual Studio)

[← Cryptography](../README.md) · [C version](../C-Programs/)

The same eight categories as the [C version](../C-Programs/), written in **modern C++17**. CNG handles are wrapped in RAII classes, so nothing leaks when an error happens. Errors are C++ exceptions that carry the `NTSTATUS`. Byte buffers are `std::vector<uint8_t>`. It uses Windows CNG (`bcrypt.h`), with no extra libraries.

## Files by API category

| File | Category | APIs and what is checked |
|---|---|---|
| [`include/cng.hpp`](include/cng.hpp), [`src/cng.cpp`](src/cng.cpp) | Wrapper | `cng::Algorithm`, `cng::Key` (RAII), `cng::Error`, hex helpers, reporter |
| [`src/rng.cpp`](src/rng.cpp) | Random numbers | `cng::random_bytes()` over `BCryptGenRandom` |
| [`src/hash.cpp`](src/hash.cpp) | Hash | `cng::hash()`; SHA-256/384/512 known answers; avalanche |
| [`src/hmac.cpp`](src/hmac.cpp) | MAC (hash-based) | `cng::hmac()`; RFC 4231 test case 2 |
| [`src/symmetric.cpp`](src/symmetric.cpp) | Symmetric cipher | `cng::aes_key()`; AES-ECB known answer + pattern leak, AES-CBC, AES-GCM with tamper and AAD checks |
| [`src/cmac.cpp`](src/cmac.cpp) | MAC (cipher-based) | `cng::cmac_aes()`; RFC 4493; SecOC 24-bit truncation |
| [`src/kdf.cpp`](src/kdf.cpp) | Key derivation | PBKDF2 (`BCryptDeriveKeyPBKDF2`), HKDF-SHA256 (RFC 5869) |
| [`src/rsa.cpp`](src/rsa.cpp) | Asymmetric: RSA | `cng::generate_key_pair()`; RSA-3072 OAEP + PSS |
| [`src/ecc.cpp`](src/ecc.cpp) | Asymmetric: ECC | ECDSA P-256 challenge–response, ECDH P-256, X25519 |
| [`src/main.cpp`](src/main.cpp) | Runner | Runs all categories, or the ones you name |

## Build and run in Visual Studio

1. Open `Knowledge-Nexus\06_Cryptography\CPP-Programs\CryptoCpp.sln` (Visual Studio 2026, v145 toolset, **Desktop development with C++** workload).
2. Choose **x64** and **Debug** or **Release**, then **Build → Build Solution** (`Ctrl+Shift+B`).
3. **Ctrl+F5** to run. The summary line at the end should read `0 failed`.
4. To run one category: **Project → Properties → Debugging → Command Arguments**, for example `symmetric`. Use `list` to see all names.

You can also open the folder with **File → Open → Folder** (CMake), or run `msbuild CryptoCpp.sln /p:Configuration=Release /p:Platform=x64`.

## Why C++ looks different from C here

| Topic | C version | C++ version |
|---|---|---|
| Cleanup | `goto cleanup` + manual `BCryptDestroyKey` | Destructors (`cng::Key`, `cng::Algorithm`) |
| Errors | `NTSTATUS` checked by `CHECK()` | `cng::check()` throws `cng::Error` |
| Buffers | Fixed arrays + lengths | `std::vector<uint8_t>` sized by the API |
| Compare | `ct_equal(a, b, len)` | `cng::ct_equal(a, b)` |

**Add your own category:** create `src/mything.cpp` with `void demo_mything()`, declare it at the bottom of `cng.hpp`, add a line to `kDemos` in `main.cpp`, and add the file to the project (**right-click Source Files → Add → Existing Item**).
