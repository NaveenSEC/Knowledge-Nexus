# Infineon AURIX TC3xx secure boot (TriCore + HSM)

AURIX TC3xx is Infineon's second-generation TriCore MCU family (TC33x … TC39x), the most common safety MCU in powertrain, chassis, gateway and ADAS safety controllers. Each device has an embedded **HSM**: a separate 32-bit CPU with protected memory, AES, TRNG and (on TC3xx) ECC-256 and SHA-256 accelerators. The HSM verifies the TriCore software before or while it runs.

> [!WARNING]
> **Heads-up: how this content was made.** Written from **publicly available documents** (vendor product pages, public application notes, open-source documentation), linked under References, **with the help of Claude** (Anthropic's AI assistant). It is a high-level concept, not a vendor manual: check the original sources and your vendor documentation before relying on it.

> Written from public, high-level information. Add your project's details in your own words, and keep vendor NDA material (register names, fuse maps, key formats, internal tools) out of this public repository.

![Infineon AURIX TC3xx secure boot (TriCore + HSM) flow](AURIX_TC3xx_Secure_Boot_Flow.png)

## Boot flow in words

1. **Reset · start-up software (SSW):** Firmware in ROM evaluates the user configuration blocks (UCB): boot mode, protections, whether the HSM starts first
2. **HSM boots from protected flash:** HSM firmware loads keys and reference values from HSM-only memory
3. **HSM verifies the TriCore bootloader:** CMAC with a secret key, or ECDSA-256 signature with SHA-256 using the hardware accelerators
4. **Application checked (at start or in background):** Large applications verified in blocks to meet the start-up time budget
5. **TriCore cores run:** HSM keeps serving crypto (SecOC CMAC, key storage, TRNG) through the HSM bridge

- **If a check fails:** HSM holds the TriCore cores in reset, or lets only a recovery bootloader run; keys tied to secure boot stay locked
- **Debug:** Debug access (OCDS) can be locked with a password in the UCBs; the HSM has its own debug lock

## Key concepts

- **HSM:** separate 32-bit CPU with access-protected memory for keys and unique IDs
- **TC3xx crypto:** AES-128, TRNG, plus PKC ECC-256 and SHA2-256 accelerators (TC3xx HSM only, per Infineon)
- **UCBs:** user configuration blocks hold boot and protection settings; mis-programming can lock the device ⛔
- **HSM firmware** comes from vendors (ETAS, Vector, wolfSSL, …) and implements secure boot, secure flashing, SecOC keys

## How it differs

| Compared with | Difference |
|---|---|
| vs AURIX TC4x | TC4x replaces the HSM with the CSRM + CSS cluster: 5–15× faster, more parallel crypto |
| vs RH850 ICU-M | Similar idea (security core verifies host code); different CPU, flash layout and vendor tools |

## To add

- [ ] HSM firmware vendor and version
- [ ] Which areas are verified at start and which in background
- [ ] UCB protection plan and recovery strategy
- [ ] Secure flashing flow with UDS 0x29

## Related

- [AURIX TC4x secure boot](../Infineon-AURIX-TC4x-Secure-Boot/)
- [HSM concept](../HSM-Concept/)
- [RH850 secure boot](../RH850-Secure-Boot/)
- [SecOC flow](../../06_Cryptography/docs/08-flow-diagrams.md#autosar-secoc)
- [All chips compared](../README.md#secure-boot-across-chips)

## References

- Infineon AURIX security solutions (HSM): https://infineon.com/cms/en/product/microcontroller/32-bit-tricore-microcontroller/aurix-security-solutions

Diagram source: [diagram-sources](diagram-sources/)
