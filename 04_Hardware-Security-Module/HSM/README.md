# Hardware Security Modules (HSM)

An **HSM** is dedicated, tamper-resistant hardware that **generates, stores and uses keys** without ever exposing them to the main processor. There are two very different families: **automotive/embedded HSMs** inside microcontrollers, and **data-centre HSMs** that protect PKI roots, code-signing keys and payment systems.

![HSM architecture](HSM_Architecture.png)

## Automotive / embedded HSMs

| Part | What it contains |
|---|---|
| **Secure core** | Its own CPU (often Cortex-M) running HSM firmware; boots and verifies itself first, then the host (secure boot) |
| **Crypto accelerators** | AES (ECB/CBC/CTR/GCM), CMAC, SHA-2, ECC/RSA (PKA), TRNG |
| **Key store** | Secure flash/OTP with key slots and usage flags (encrypt-only, MAC-only, no export, boot-protected ...) |
| **Host interface** | Mailbox registers / shared RAM: the host sends *jobs* with key IDs and gets results, never key bytes |
| **Protections** | Memory firewall, debug lock, tamper/glitch detection, side-channel countermeasures |

| Class | Capabilities | Examples |
|---|---|---|
| **SHE** (Secure Hardware Extension) | AES-128, CMAC, ~11 key slots, M1–M5 key update | Many MCUs; see the [SHE project](../SHE/) |
| EVITA **light** | Symmetric crypto for sensors/actuators | Small ECUs |
| EVITA **medium** | + own core, faster, optional asymmetric | Body/powertrain ECUs |
| EVITA **full** | + high-performance ECC/RSA | V2X units, gateways |
| Vendor HSMs | Infineon AURIX HSM, Renesas RH850 ICU-M, NXP S32 HSE, ST Stellar HSM | ([RH850 secure boot](../../03_Security-Architecture/RH850-Secure-Boot/), [HSM concept](../../03_Security-Architecture/HSM-Concept/)) |

**Typical automotive uses:** secure and authenticated boot, SecOC MACs, UDS 0x29 authentication, secure key update, V2X signing, debug unlock, secure logging.

## Data-centre HSMs

| Aspect | Details |
|---|---|
| Form factors | PCIe cards, network appliances, cloud HSM services |
| Vendors (examples) | Thales Luna, Entrust nShield, Utimaco, Marvell (in cloud HSMs), AWS CloudHSM / Azure Managed HSM / Google Cloud HSM |
| APIs | **PKCS#11** (Cryptoki), Microsoft CNG/KSP, Java JCE, **KMIP**, vendor REST |
| Assurance | **FIPS 140-3** (levels 1–4), Common Criteria, PCI PTS HSM (payments) |
| Uses | Root and issuing **CAs**, **code signing** (ECU firmware, OTA), TLS keys, database encryption keys, payment PIN processing, **ECU key injection** at the factory |
| Access control | Roles (security officer, crypto user), **M-of-N** quorum smart cards, audit logs |

### FIPS 140-3 levels

| Level | Adds |
|---|---|
| 1 | Approved algorithms; no physical security required |
| 2 | Tamper-evidence, role-based authentication |
| 3 | Tamper-resistance (zeroise on attack), identity-based authentication, physical separation of key I/O |
| 4 | Full envelope protection, environmental-attack protection (voltage, temperature) |

## Key lifecycle (both families)

```
Generate (inside HSM, TRNG) → Store (key slot / wrapped) → Distribute (wrapped, authenticated: SHE M1–M5, PKCS#11 wrap)
   → Use (by handle, with usage policy) → Rotate / update → Back up (wrapped, M-of-N) → Revoke → Destroy (zeroise)
```

## Hands-on in this repo

- [SHE project](../SHE/): Python + C99 SHE emulator with the full M1–M5 key update protocol and tests.
- [Cryptography](../../06_Cryptography/): CMAC (lab 04), signatures (lab 08), certificate chains (lab 10), and the [C](../../06_Cryptography/C-Programs/)/[C++](../../06_Cryptography/CPP-Programs/) programs using Windows CNG, which talks to TPM/smart-card key storage providers the same way apps talk to an HSM.
- Try **SoftHSM2** on a Raspberry Pi: a software PKCS#11 token to practise `pkcs11-tool --keypairgen`, signing and key wrapping before touching a real HSM.

## References

- NIST FIPS 140-3 and the CMVP validated-modules list: https://csrc.nist.gov/projects/cryptographic-module-validation-program
- OASIS PKCS#11 specification: https://www.oasis-open.org/committees/pkcs11/
- EVITA project (HSM classes): search "EVITA E-safety vehicle intrusion protected applications"
- AUTOSAR SWS Crypto Driver / CryIf / CSM: https://www.autosar.org/standards
