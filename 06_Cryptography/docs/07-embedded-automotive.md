# 🚗 Cryptography in Embedded and Automotive Systems

[🏠 Back to index](../README.md)  ·  **Status legend:** ✅ Recommended  ·  ⚠️ Legacy / use with care  ·  ❌ Broken / do not use

> 📈 **Flow diagrams** for every concept on this page, each with a *How it differs* hint: [Flow diagrams](08-flow-diagrams.md#g-protocols-and-automotive)

---

The same algorithms as in the rest of this guide, placed where they are actually used on an ECU or SoC, with links to the other parts of this repo.

## Where each algorithm shows up

| Use case | Algorithms | Where the key lives | In this repo |
|---|---|---|---|
| **Secure boot** | RSA-PSS or ECDSA P-256/P-384, SHA-256/384 | Hash of the root public key in **OTP fuses**; private key in the OEM's signing HSM | [Secure Boot](../../03_Security-Architecture/Security-Concepts/Secure-Boot.md), [RH850](../../03_Security-Architecture/RH850-Secure-Boot/), [Dragon Q6A flow](../../02_Development-Boards/Dragon-Q6A-QCS6490/Secure-Boot-and-APDP/Secure-Boot-Flow.md), [lab 10](../labs/10_certificate_chain.py) |
| **Secure debug / JTAG** | ECDSA or RSA challenge–response; signed debug policy | Fuses + OEM signing HSM | [Secure JTAG](../../03_Security-Architecture/Security-Concepts/Secure-JTAG.md), [APDP flow](../../02_Development-Boards/Dragon-Q6A-QCS6490/Secure-Boot-and-APDP/APDP-Debug-Policy-Flow.md) |
| **SHE key update** | AES-128, AES-CMAC, Miyaguchi–Preneel KDF (M1–M5) | SHE key slots | [SHE project](../../04_Hardware-Security-Module/SHE/) |
| **In-vehicle messages (SecOC)** | AES-128-CMAC truncated to 24–64 bits + freshness counter | SHE/HSM key slot per message group | [lab 04](../labs/04_cmac_secoc.py), `cmac.c` / `cmac.cpp` |
| **Diagnostics: UDS 0x27** ⚠️ | Seed–key with a shared secret (often weak, OEM-specific) | Same secret in every ECU of a type | [Diagnostic Sessions](../../03_Security-Architecture/Diagnostic-Sessions/) |
| **Diagnostics: UDS 0x29** ✅ | X.509 certificates, ECDSA P-256 proof of ownership | Tester key in a backend HSM / PKI | [Diagnostic Sessions](../../03_Security-Architecture/Diagnostic-Sessions/), [lab 08](../labs/08_signatures.py), `ecc.c` |
| **Ethernet / DoIP / backend** | TLS 1.3: ECDHE (X25519/P-256), AES-GCM, ECDSA certificates | HSM or TEE | [TLS](05-tls.md) |
| **V2X** | IEEE 1609.2 / ETSI: ECDSA P-256 or brainpool, pseudonym certificates | HSM / secure element | [ECC](02-asymmetric/ecc.md) |
| **OTA updates** (UN R156) | Signed metadata + images (e.g. Uptane), AES-GCM for confidentiality | Offline root keys, online timestamp keys | [lab 10](../labs/10_certificate_chain.py) |
| **Storage encryption** | AES-XTS (inline crypto engine), keys wrapped by the TEE | TEE / hardware key ladder | [Dragon Q6A verification](../../02_Development-Boards/Dragon-Q6A-QCS6490/Secure-Boot-and-APDP/Feature-Verification.md) |
| **Random numbers** | TRNG + DRBG (SP 800-90A/B) | HSM | [Supporting primitives](04-supporting-primitives.md#random-number-generation) |

## Hardware that does the crypto

| Block | Typical algorithms | Key protection | See |
|---|---|---|---|
| **SHE** | AES-128 ECB/CBC, CMAC, TRNG | 11+ key slots with write-protect, boot-protect and debugger-protect flags | [SHE](../../04_Hardware-Security-Module/SHE/) |
| **HSM (EVITA light/medium/full)** | AES, CMAC, SHA-2, RSA, ECC, TRNG; often its own secure CPU | Keys never leave the HSM; secure boot of the HSM first | [HSM Concept](../../03_Security-Architecture/HSM-Concept/) |
| **TEE (TrustZone / QTEE / OP-TEE)** | Software crypto + crypto engine, secure storage | Hardware-unique key, RPMB | [TEE](../../04_Hardware-Security-Module/TEE/), [QTEE](../../04_Hardware-Security-Module/QTEE/) |
| **Inline crypto engine** | AES-XTS for UFS/eMMC | Keys loaded by the TEE, can be hardware-wrapped | [Dragon Q6A](../../02_Development-Boards/Dragon-Q6A-QCS6490/) |

## Embedded-specific risks

| Risk | Example | Defence |
|---|---|---|
| **Side-channel attacks** (power, EM, timing) | Recover an AES key from a few thousand power traces with a ChipWhisperer | Masked or hardened hardware crypto; constant-time code |
| **Fault injection** (voltage or clock glitch, laser) | Skip the signature check in a bootloader | Double checks, redundant comparisons, glitch detectors, checking the result in ROM |
| **Same key in every device** | One extracted UDS 0x27 secret unlocks a whole fleet | Per-device keys derived from a master key in a backend HSM |
| **Weak or no RNG at boot** | Duplicate ECDSA nonces or RSA primes across devices | TRNG with health tests; deterministic ECDSA |
| **Short MAC truncation** | SecOC with an 8–16 bit MAC can be brute-forced | ≥ 24 bits plus rate-limiting and IDS reporting |
| **Long vehicle lifetime** | Cars built today drive for 15–20 years, past the expected arrival of quantum computers | Crypto agility, plan for [post-quantum](03-post-quantum/overview.md) migration; hash-based signatures (LMS/XMSS) for boot ROMs |

## Key lifecycle checklist

1. **Generate** keys in an HSM, never on a laptop.
2. **Inject** them at the factory over an authenticated, encrypted channel (SHE M1–M5, HSM key import).
3. **Use** them inside the HSM/SHE only; the application sees key IDs, not key bytes.
4. **Rotate and update** with signed updates; anti-rollback counters.
5. **Revoke** through certificate revocation, key slot invalidation or fuse-based key revocation.
6. **Destroy** at end of life with a secure erase or a "field return" debug policy that doesn't expose production keys.

**Try it:** [Python labs](../labs/) · [C (Visual Studio)](../C-Programs/) · [C++ (Visual Studio)](../CPP-Programs/)

---

⬅️ [📊 Comparisons](06-comparisons.md)  ·  🏠 [Index](../README.md)  ·  [📈 Flow diagrams](08-flow-diagrams.md) ➡️

