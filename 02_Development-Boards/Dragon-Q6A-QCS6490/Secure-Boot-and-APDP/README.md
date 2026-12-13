# Dragon Q6A (QCS6490): Secure Boot and APDP

How secure boot and the APDP debug policy work on the Qualcomm QCS6490, the SoC on the Radxa Dragon Q6A. Everything here comes from Qualcomm's **public** Dragonwing / Qualcomm Linux security guides, which list the QCS6490 (code name *kodiak*) explicitly.

| Page | What it covers |
|---|---|
| [Secure Boot flow](Secure-Boot-Flow.md) | Keys → signing → fuse blower (`sec.elf`) → boot chain checks, with the QCS6490 fuse map and commands |
| [APDP debug policy flow](APDP-Debug-Policy-Flow.md) | Re-opening JTAG, logs and crash dumps on one secure-boot device with a signed, serial-bound `apdp.mbn` |
| [What else you can verify](Feature-Verification.md) | QTEE, RPMB, secure PIL, SMMU, hardware crypto and RNG, ICE / fscrypt, SELinux, hardening, debug exposure: how to check each, expected results, risk level |
| [`verify_security.sh`](verify_security.sh) | Read-only script that runs those checks on the board and prints a PASS / WARN / MISS report |

![Secure boot flow](Secure_Boot_Flow.png)

![APDP flow](APDP_Flow.png)

> **Read this before you touch the fuses.** Blowing QFPROM fuses is permanent. On the Dragon Q6A the boot firmware in SPI NOR is built by Radxa. Once secure boot is fused you must sign *every* boot image yourself, including Radxa's firmware, or the board will not boot. Radxa does not publish a secure-boot provisioning flow for this board. Do the [safe practice path](Secure-Boot-Flow.md#safe-practice-path-no-fuses-blown) first, and only blow fuses on a spare board.

## Where this fits

- Concepts and the differences across Qualcomm generations: [Security Concepts](../../../03_Security-Architecture/Security-Concepts/) ([Secure Boot](../../../03_Security-Architecture/Security-Concepts/Secure-Boot.md), [Secure JTAG](../../../03_Security-Architecture/Security-Concepts/Secure-JTAG.md), [Root of Trust](../../../03_Security-Architecture/Security-Concepts/Root-of-Trust.md))
- The same ideas on the automotive SA8255: [Qualcomm-SA8255-Secure-Boot](../../../03_Security-Architecture/Qualcomm-SA8255-Secure-Boot/) and [Qualcomm-SA8255-Secure-JTAG](../../../03_Security-Architecture/Qualcomm-SA8255-Secure-JTAG/)
- The board itself: [Dragon Q6A overview](../README.md) and [comparison](../Comparison.md)

## Glossary

| Term | Meaning |
|---|---|
| PBL | Primary boot loader in ROM; the first code that runs and the start of the chain of trust |
| XBL | eXtensible boot loader (DDR init, loads the next images) |
| QFPROM | One-time-programmable fuses holding the root key hash, secure-boot enables, debug disables and anti-rollback |
| PK hash 0 | 384-bit SHA-384 hash of the OEM root certificate, fused into the chip |
| SecTools v2 | Qualcomm's tool for signing images, generating the fuse blower `sec.elf` and the debug policy `apdp.mbn` |
| `sec.elf` | Signed fuse-blower image; when the device boots with it, the listed fuses are blown |
| APDP | Application processor debug policy: a signed `apdp.mbn` that opens selected debug features on one secure-boot device |
| VIP | Validated image programming: flashing method required once secure boot is on |
| EDL | Emergency download mode (Dragon Q6A: hold the EDL button while powering on) |

## Not in this repo (on purpose)

The SecTools v2 user guides (Fuse Blower, Secure Image, Secure Debug) are for licensed users only. Keep their contents, internal security profiles, real keys, OEM IDs and device serial numbers out of this repository. All IDs and serials on these pages are Qualcomm's public examples (`0xabcd`, `0xabcdabcd`) or placeholders.
