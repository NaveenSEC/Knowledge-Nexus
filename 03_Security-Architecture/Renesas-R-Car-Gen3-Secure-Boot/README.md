# Renesas R-Car Gen3 secure boot

R-Car Gen3 SoCs (H3, M3, E3, D3 for cockpit/IVI; V3M, V3H for ADAS cameras) run Linux, Android or QNX on Arm Cortex-A cores with Cortex-R7 real-time cores. Secure boot starts in the boot ROM with a key anchored in OTP, then uses Trusted Firmware-A stages and OP-TEE before the OS.

> [!WARNING]
> **Heads-up: how this content was made.** Written from **publicly available documents** (vendor product pages, public application notes, open-source documentation), linked under References, **with the help of Claude** (Anthropic's AI assistant). It is a high-level concept, not a vendor manual: check the original sources and your vendor documentation before relying on it.

> Written from public, high-level information. Add your project's details in your own words, and keep vendor NDA material (register names, fuse maps, key formats, internal tools) out of this public repository.

![Renesas R-Car Gen3 secure boot flow](RCar_Gen3_Secure_Boot_Flow.png)

## Boot flow in words

1. **Reset · boot ROM:** Reads the secure-boot mode and the root-key reference from OTP
2. **Boot ROM verifies the first loader:** Signature check of the initial program loader / TF-A BL2 with the OTP-anchored key
3. **BL2 verifies BL31, BL32 and BL33:** TF-A secure monitor (BL31), OP-TEE (BL32) and U-Boot (BL33), using TF-A trusted board boot certificates
4. **U-Boot verifies the OS:** Signed FIT image (kernel + DTB), or the hypervisor / QNX IFS
5. **OS runs:** OP-TEE provides secure storage and key services; dm-verity for the root file system

- **If a check fails:** Stop in the failing stage; boot a recovery image only if it is signed
- **Real-time side:** The Cortex-R7 / RH850 companion firmware needs its own verification path

## Key concepts

- **Root of trust:** boot ROM + key reference in OTP
- **TF-A Trusted Board Boot:** standard certificate chain for BL2 → BL31/BL32/BL33 (open source)
- **OP-TEE:** Renesas lists OP-TEE support for the Gen3e (H3e, M3e, D3e, E3e) group
- **Crypto:** Renesas lists a CAIP library for H3e/M3e/D3e/E3e/V3M and ICU-M firmware for V3H

## How it differs

| Compared with | Difference |
|---|---|
| vs R-Car Gen4 | Gen4 adds the ICUMX security CPU and starts TF-A only at BL31; Gen3 uses the full TF-A BL2 path |
| vs RH850 | RH850 is an MCU where the HSM (ICU-M) verifies flash code; R-Car is an application SoC with a multi-stage loader chain |

## To add

- [ ] Device and security package version
- [ ] Where the root key hash lives and how it is written in production
- [ ] Real-time core firmware verification
- [ ] Debug (JTAG) lock settings

## Related

- [R-Car Gen4 secure boot](../Renesas-R-Car-Gen4-Secure-Boot/)
- [RH850 secure boot](../RH850-Secure-Boot/)
- [OP-TEE](../../04_Hardware-Security-Module/OP-TEE/)
- [All chips compared](../README.md#secure-boot-across-chips)

## References

- Renesas automotive security (software per device): https://www.renesas.com/en/key-technologies/security/automotive-security
- Renesas blog, Root of trust with secure boot in RH850 and R-Car (part 2): https://www.renesas.com/br/en/blogs/achieving-root-trust-secure-boot-automotive-rh850-and-r-car-devices-part-2
- Trusted Firmware-A R-Car platform: https://trustedfirmware-a.readthedocs.io/en/latest/plat/rcar3.html

Diagram source: [diagram-sources](diagram-sources/)
