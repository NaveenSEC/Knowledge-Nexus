# AUTOSAR HSM-integration examples (C, buildable everywhere, tested)

[← HSM integration](../06-HSM-Integration.md) · [Run on Raspberry Pi / Dragon Q6A](../08-Run-on-Raspberry-Pi-and-Dragon.md)

> [!WARNING]
> **Heads-up: how this content was made.** Written **with the help of Claude** (Anthropic's AI assistant), 15 Dec 2026. **No external libraries**: AES-128-CMAC is built in and checked against the **RFC 4493 test vectors**; random numbers come from the OS (BCryptGenRandom on Windows, /dev/urandom on Linux). API names and signatures follow the public AUTOSAR SWS (Csm, SecOC, Dcm). This is a **learning model**: `Csm_HostStub.c` stands in for Csm → CryIf → Crypto → HSM, and the keys are **lab keys**. The built-in AES is table-based and **not side-channel hardened**; in a real ECU the HSM does the crypto.

## What was built and run

| Build | Result |
|---|---|
| Linux gcc 13, `-Wall -Wextra -Wconversion -Wshadow -Werror` | ✅ 19/19 tests |
| clang 18, additionally `-Wsign-conversion -Wcast-qual -Wstrict-prototypes` | ✅ 19/19 tests |
| Repo-wide CMake + CTest (Linux) | ✅ all tests incl. `AutosarHsmExamples` |
| arm64 cross build (Raspberry Pi / Dragon Q6A CPU), run under QEMU | ✅ 19/19 tests; arm64 receiver verifies x86 transmitter |
| Windows x64 and x86 with MinGW (Windows code path, `bcrypt`) | ✅ compiles with `-Werror` (could not be executed here) |
| Visual Studio 2026 (v145) project `AutosarHsmExamples` in `Knowledge-Nexus.sln` | Set up like the other repo projects (`/W4 /sdl /utf-8`, links `bcrypt.lib`); please build once on your machine |
| `secoc_node` over UDP (normal, replay, tamper, restart with/without NvM) | ✅ |
| `secoc_node` over SocketCAN | Compiled; needs CAN hardware or `vcan` (not available in the build sandbox) |

## Files

| File | Shows |
|---|---|
| `Autosar_Stub_Types.h` | `Std_ReturnType`, `Crypto_OperationModeType`, `Crypto_VerifyResultType`, Dcm NRC types |
| `Aes128Cmac.c/.h` | Portable AES-128 encryption + AES-CMAC (RFC 4493), constant-time compare |
| `HostRng.c/.h` | OS random generator as "HSM TRNG" |
| `Csm_HostStub.c/.h` | `Csm_MacGenerate`, `Csm_MacVerify` (MAC length in **bits**), `Csm_RandomGenerate`; job → "HSM key slot" |
| `FvM.c/.h` | Freshness Value Manager: `SecOC_GetTxFreshness`, `SecOC_GetRxFreshness` (LSB replacement, wrap, retries, acceptance window, replay rejection), NvM hooks |
| `MiniSecOC.c/.h` | Secured PDU = authentic PDU ‖ truncated FV ‖ truncated MAC; MAC over DataId ‖ PDU ‖ full FV |
| `Dcm_SecurityCallouts.c/.h` | 0x27 `GetSeed` (TRNG) / `CompareKey` (CMAC verify), one key per seed, attempt counter → NRC 0x35/0x36/0x37 |
| `SecureBootGate.c/.h` | Secure-boot status → BswM-style mode decision with glitch-hardened double check |
| `test_main.c` | 19 tests: 4 CMAC KATs, SecOC round trip/replay/tamper/lost messages/NvM, 0x27 brute force, boot gating |
| `secoc_node.c` | **Two-board demo** (Linux): tx / rx / attack-replay / attack-tamper over **SocketCAN** or **UDP** |
| `AutosarHsmExamples.vcxproj`, `CMakeLists.txt`, `Makefile` | Visual Studio, CMake, make |

## Build and run

**Visual Studio 2026 (Windows):** open `Knowledge-Nexus.sln` → solution folder **AUTOSAR** → `AutosarHsmExamples` → Set as Startup Project → Ctrl+F5. Or run `build_all_vs2026.bat` from the repo root.

**CMake (Windows, Linux, Pi, Dragon):**

```bash
cmake -S . -B build && cmake --build build --config Release
ctest --test-dir build -C Release        # Linux also builds secoc_node
```

**make (Linux / WSL / Pi / Dragon):**

```bash
make all && ./autosar_hsm_examples
```

Output:

```text
== AES-128-CMAC known-answer tests (RFC 4493) ==
[PASS] CMAC example 1 (empty message)
[PASS] CMAC example 2 (16 bytes)
[PASS] CMAC example 3 (40 bytes)
[PASS] CMAC example 4 (64 bytes)
== SecOC (AES-128-CMAC, 8-bit FV, 32-bit MAC) ==
[PASS] Tx builds secured PDU
  secured PDU:  0064123400000000017db40177
[PASS] Rx verifies and forwards authentic PDU
[PASS] Replay of the same secured PDU is rejected
[PASS] Tampered payload (1 bit) is rejected
[PASS] After 300 lost PDUs (FV LSBs wrapped) receiver resynchronises via retries
[PASS] Transmitter counter reset (no NvM) -> receiver rejects (shows why persistence matters)
[PASS] With counter restored from NvM, communication works again
== Dcm 0x27 via HSM ==
[PASS] GetSeed uses HSM TRNG
  seed:         c52d9532927194fceff9ba752311063b
[PASS] Correct key unlocks
[PASS] Key reuse without new seed refused
  NRC after 3 wrong keys: 0x36
[PASS] 3 wrong keys -> NRC 0x36 exceededNumberOfAttempts
[PASS] Further seed requests -> NRC 0x37 (delay)
== Secure-boot gating ==
[PASS] Status PASSED (read twice) -> secure RUN mode
[PASS] Status FAILED -> limp-home, keys locked
[PASS] Inconsistent reads (glitch) -> limp-home

ALL TESTS PASSED (0 failure(s))
```

Reading the secured PDU: `0064123400000000` authentic PDU · `01` truncated freshness · `7db40177` truncated CMAC (32 bits). The seed differs per run.

**Two boards / two terminals:** see [08 Run on Raspberry Pi and Dragon Q6A](../08-Run-on-Raspberry-Pi-and-Dragon.md).

```bash
./secoc_node rx udp:127.0.0.1:5000 &        # or: rx can:can0
./secoc_node tx udp:127.0.0.1:5000 -n 5     # or: tx can:can0
```

## Exercises

1. Change `SECOC_MAC_TRUNC_BITS` to 24 and 64; observe the PDU length.
2. Set `FVM_ACCEPT_WINDOW` to `0x80`: the "300 lost PDUs" test now fails. Why is that a security/availability trade-off?
3. Remove `seedValid = FALSE` in `App_CompareKey_Level1`: which attack becomes possible?
4. Replace `Csm_HostStub.c` with a TPM 2.0 or secure-element backend (Pi/Dragon) or with your vendor's Crypto driver (MCU): SecOC and Dcm code stay the same.
