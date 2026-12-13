# NXP S32G secure boot (HSE)

The S32G is NXP's vehicle network processor for gateways and domain/zonal controllers: Cortex-M7 real-time cores, Cortex-A53 application cores, a packet-forwarding engine and an **HSE** (Hardware Security Engine) secure subsystem. After reset, the HSE M7 core is the only CPU running, and it decides whether and what to verify before the other cores start.

> [!WARNING]
> **Heads-up: how this content was made.** Written from **publicly available documents** (vendor product pages, public application notes, open-source documentation), linked under References, **with the help of Claude** (Anthropic's AI assistant). It is a high-level concept, not a vendor manual: check the original sources and your vendor documentation before relying on it.

> Written from public, high-level information. Add your project's details in your own words, and keep vendor NDA material (register names, fuse maps, key formats, internal tools) out of this public repository.

![NXP S32G secure boot (HSE) flow](S32G_Secure_Boot_Flow.png)

## Boot flow in words

1. **Reset · BootROM on the HSE M7:** Only the HSE core runs; BootROM reads the IVT (image vector table) from flash
2. **BOOT_SEQ = 1 → start HSE firmware:** Secure boot: BootROM hands control to the HSE firmware instead of directly to customer code
3. **HSE verifies SMRs linked in the CR table:** Secure Memory Regions (bootloader, app) are verified with installed keys; the Core Reset table says which core to start with which SMRs
4. **Release the selected core:** M7_0 or A53_0 starts from the verified image; further SMRs can be verified on demand (e.g. A53 TF-A / Linux FIP)
5. **A53 chain:** TF-A → U-Boot → Linux with its own signature checks; HSE provides crypto and key services at runtime

- **If a check fails:** The core linked to the failing SMR is not released (or an alternative backup image is used); status readable from HSE attributes
- **Configuration once:** SMR and CR entries are installed once (authorised); afterwards the device boots securely on every reset

## Key concepts

- **HSE:** secure subsystem with its own M7 core, ROM and firmware
- **IVT boot configuration word:** `BOOT_SEQ` enables secure boot; `BOOT_TARGET` selects M7_0 or A53_0
- **SMR** (Secure Memory Region) + **CR** (Core Reset) table define what is verified before which core starts
- **On-demand SMR:** entries not linked to the CR table are verified only when the host asks

## How it differs

| Compared with | Difference |
|---|---|
| vs S32K3 | Same HSE concept (HSE_B on S32K3); S32G adds application cores and external flash images |
| vs R-Car S4 | Both are gateway SoCs; S4 uses the ICUMX security CPU |

## To add

- [ ] SMR/CR layout for your bootloader and application
- [ ] Key installation and lifecycle (OEM_PROD / IN_FIELD)
- [ ] A53 chain (TF-A, U-Boot, kernel) signing
- [ ] Debug authorisation

## Related

- [NXP S32K3 secure boot](../NXP-S32K3-Secure-Boot/)
- [R-Car Gen4 secure boot](../Renesas-R-Car-Gen4-Secure-Boot/)
- [HSM concept](../HSM-Concept/)
- [All chips compared](../README.md#secure-boot-across-chips)

## References

- NXP AN13456, S32G3 Boot Process: https://NXP.com/docs/en/application-note/AN13456.pdf
- NXP community, S32G secure boot (public PDF): https://community.nxp.com/pwmxy87654/attachments/pwmxy87654/nxp-designs%40tkb/736/9/S32G_Secure_boot_20240125_v2_Eng.pdf
- NXP community, on-demand SMR: https://community.nxp.com/t5/S32G/Secure-Boot-Failure-Facing-Reset-after-SMR-configuration/m-p/2041568

Diagram source: [diagram-sources](diagram-sources/)
