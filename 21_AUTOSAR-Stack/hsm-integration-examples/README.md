# AUTOSAR HSM-integration examples (C, host build, tested)

[← HSM integration](../06-HSM-Integration.md)

> [!WARNING]
> **Heads-up: how this content was made.** Written **with the help of Claude** (Anthropic's AI assistant), 15 Dec 2026, and **built and run** on Linux (gcc, OpenSSL 3.0.13). API names and signatures follow the public AUTOSAR SWS (Csm, SecOC, Dcm). This is a **learning model**: `Csm_HostStub.c` replaces Csm → CryIf → Crypto → HSM with OpenSSL, and the keys are **lab keys** (RFC 4493 sample key and a test pattern). In a real ECU the keys are in HSM slots and never in source code.

| File | Shows |
|---|---|
| `Autosar_Stub_Types.h` | `Std_ReturnType`, `Crypto_OperationModeType`, `Crypto_VerifyResultType`, Dcm NRC types |
| `Csm_HostStub.c/.h` | `Csm_MacGenerate`, `Csm_MacVerify` (MAC length in **bits**, constant-time compare), `Csm_RandomGenerate`; job → "HSM key slot" mapping |
| `FvM.c/.h` | Freshness Value Manager: `SecOC_GetTxFreshness`, `SecOC_GetRxFreshness` (LSB replacement, wrap, retries, acceptance window, replay rejection), NvM restore hook |
| `MiniSecOC.c/.h` | Secured PDU = authentic PDU ‖ 8-bit truncated FV ‖ 32-bit truncated MAC; MAC input = DataId ‖ PDU ‖ full FV |
| `Dcm_SecurityCallouts.c` | 0x27 `GetSeed` (HSM TRNG) / `CompareKey` (CMAC verify in HSM), one key per seed, attempt counter → NRC 0x35/0x36/0x37 |
| `SecureBootGate.c` | Secure-boot status → BswM-style mode decision with glitch-hardened double check |
| `test_main.c` | 15 tests: round trip, replay, tamper, lost messages, counter reset without NvM, 0x27 brute force, boot gating |

## Build and run

```bash
# Linux / WSL / MSYS2 (needs OpenSSL 3 development headers: libssl-dev)
make test
```

Output (Dec 2026 run; seed and MAC bytes differ per run/counter):

```text
== SecOC (AES-128-CMAC, 8-bit FV, 32-bit MAC) ==
[PASS] Tx builds secured PDU
  secured PDU:  0064123400000000017db40177
[PASS] Rx verifies and forwards authentic PDU
[PASS] Replay of the same secured PDU is rejected
[PASS] Tampered payload (1 bit) is rejected
[PASS] After 300 lost PDUs (FV LSBs wrapped) receiver resynchronises via retries
[PASS] Transmitter counter reset (no NvM) → receiver rejects (shows why persistence matters)
[PASS] With counter restored from NvM, communication works again
== Dcm 0x27 via HSM ==
[PASS] GetSeed uses HSM TRNG
  seed:         c4eb1ebe92bb2551fd51f860c321384d
[PASS] Correct key unlocks
[PASS] Key reuse without new seed refused
  NRC after 3 wrong keys: 0x36
[PASS] 3 wrong keys → NRC 0x36 exceededNumberOfAttempts
[PASS] Further seed requests → NRC 0x37 (delay)
== Secure-boot gating ==
[PASS] Status PASSED (read twice) → secure RUN mode
[PASS] Status FAILED → limp-home, keys locked
[PASS] Inconsistent reads (glitch) → limp-home

ALL TESTS PASSED (0 failure(s))
```

Reading the secured PDU: `0064123400000000` authentic PDU · `01` truncated freshness (LSB of counter 1) · `7db40177` truncated CMAC (32 bits).

## Exercises

1. Change `SECOC_MAC_TRUNC_BITS` to 24 and 64; observe the PDU length.
2. Set `FVM_ACCEPT_WINDOW` to `0x80` and rerun: the "300 lost PDUs" test now fails. Why is that a security/availability trade-off?
3. Remove `seedValid = FALSE` in `App_CompareKey_Level1`: which attack becomes possible?
4. Port `Csm_HostStub.c` to your HSM vendor's Crypto driver by deleting it and linking the real Csm.

## Note on Visual Studio

These files are plain C99. To build in Visual Studio, add them to a console project and link OpenSSL 3 (e.g. vcpkg `openssl`). They are not part of `Knowledge-Nexus.sln` because of the OpenSSL dependency.
