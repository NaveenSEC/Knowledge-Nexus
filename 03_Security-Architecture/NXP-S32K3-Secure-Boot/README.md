# NXP S32K3 secure boot (HSE_B)

The S32K3 is NXP's Cortex-M7 automotive MCU family for body, zone and general ECUs. Its secure core is **HSE_B**. After reset the Secure Boot Assist Flash (**SBAF**) runs first on HSE_B, parses the IVT, performs secure boot and then starts the application core.

> [!WARNING]
> **Heads-up: how this content was made.** Written from **publicly available documents** (vendor product pages, public application notes, open-source documentation), linked under References, **with the help of Claude** (Anthropic's AI assistant). It is a high-level concept, not a vendor manual: check the original sources and your vendor documentation before relying on it.

> Written from public, high-level information. Add your project's details in your own words, and keep vendor NDA material (register names, fuse maps, key formats, internal tools) out of this public repository.

![NXP S32K3 secure boot (HSE_B) flow](S32K3_Secure_Boot_Flow.png)

## Boot flow in words

1. **Reset · SBAF on HSE_B:** Secure Boot Assist Flash initialises the system and parses the IVT
2. **Choose the mode:** Basic Secure Boot (one app core, GMAC with a key derived from the ADKP) or Advanced Secure Boot (SMR/CR tables)
3. **Verify the application:** Basic: GMAC tag over the app; Advanced: each SMR verified with installed keys, CR table decides the core start
4. **Optional A/B swap:** Two application images; HSE can switch active partition for OTA
5. **Application core runs:** HSE firmware serves AES, CMAC, ECC, key storage, TRNG to the host

- **If a check fails:** Application core not started (or alternative image); HSE status attributes report SMR/core boot status
- **Firmware install:** HSE firmware itself is installed/updated encrypted and authenticated by HSE

## Key concepts

- **HSE_B** secure core + SBAF first-run code
- **Basic Secure Boot (BSB):** quick start, GMAC-based, single application core
- **Advanced Secure Boot (ASB):** flexible SMR + CR configuration, multiple images/cores
- **A/B swap** support for updates

## How it differs

| Compared with | Difference |
|---|---|
| vs S32G | Same HSE ideas, MCU-sized; no application cores or external Linux images |
| vs AURIX TC3xx | HSE is firmware-defined by NXP with SMR/CR services; AURIX HSM firmware comes from third parties |

## To add

- [ ] BSB vs ASB decision and why
- [ ] Key derivation and ADKP handling (never in source code)
- [ ] A/B swap and rollback policy
- [ ] Debug lock (lifecycle)

## Related

- [NXP S32G secure boot](../NXP-S32G-Secure-Boot/)
- [Infineon AURIX TC3xx](../Infineon-AURIX-TC3xx-Secure-Boot/)
- [HSM concept](../HSM-Concept/)
- [All chips compared](../README.md#secure-boot-across-chips)

## References

- NXP AN13465, S32K3xx Secure Boot: https://www.nxp.com/docs/en/application-note/AN13465.pdf
- S32K3 HSE training (public mirror): https://chenzch.github.io/NXPMCUFAQ/S32K3/S32K3%20HSE%20Training.pdf

Diagram source: [diagram-sources](diagram-sources/)
