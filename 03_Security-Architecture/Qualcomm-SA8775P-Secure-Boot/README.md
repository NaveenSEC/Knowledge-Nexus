# Qualcomm SA8775P secure boot

The SA8775P is a high-end Qualcomm automotive SoC for cockpit and driver-assistance compute. Qualcomm's public Linux documentation covers its industrial/IoT counterparts (Dragonwing IQ-9075 / QCS9075 / QCS9100), which share the same secure-boot method: QFPROM fuses, signed images and optional UEFI Secure Boot for Linux.

> [!WARNING]
> **Heads-up: how this content was made.** Written from **publicly available documents** (vendor product pages, public application notes, open-source documentation), linked under References, **with the help of Claude** (Anthropic's AI assistant). It is a high-level concept, not a vendor manual: check the original sources and your vendor documentation before relying on it.

> Written from public, high-level information. Add your project's details in your own words, and keep vendor NDA material (register names, fuse maps, key formats, internal tools) out of this public repository.

![Qualcomm SA8775P secure boot flow](SA8775P_Secure_Boot_Chain.png)

## Boot flow in words

1. **Reset · PBL in mask ROM:** Fuses: secure-boot enable, OEM root-cert hash, OEM ID / product ID, anti-rollback
2. **PBL verifies XBL and firmware:** Signed images (SecTools signing in the build); certificate chain ends at the fused hash
3. **XBL verifies TZ / hypervisor / UEFI:** Secure world, hypervisor, UEFI firmware, safety and subsystem firmware
4. **UEFI Secure Boot (Linux):** PK / KEK / db / dbx variables; UEFI verifies the signed kernel image (e.g. UKI) before booting
5. **OS and safety partitions run:** Linux / QNX / Android; mixed-criticality workloads separated by hypervisor and firewalls

- **If a check fails:** Boot stops at the failing stage; UEFI refuses unsigned kernels; secured download mode only
- **Two layers of secure boot:** Qualcomm fuse-based secure boot protects firmware; UEFI Secure Boot (not enabled by default in Qualcomm Linux) protects the OS loader and kernel

## Key concepts

- **Hardware root of trust:** root-certificate hash in QFPROM (eFuse); secure boot is only guaranteed after it is blown ⛔
- **OEM ID / product ID** in fuses bind images to your product (public docs use example values like `0xabcd`)
- **UEFI Secure Boot** adds standard PK/KEK/db keys for the Linux boot path
- **Mixed criticality:** cockpit and ADAS on one chip need isolation in addition to secure boot (see [IVI unit architecture](../../17_Automotive-IVI-Unit/01-Architecture.md))

## How it differs

| Compared with | Difference |
|---|---|
| vs SA8295P | Higher-end, cockpit + ADAS; public docs describe UEFI Secure Boot on the IoT twin |
| vs NVIDIA Orin | Both use fused public-key hashes; Orin uses BootROM → MB1 → MB2 → UEFI, Qualcomm PBL → XBL → UEFI |

## To add

- [ ] Which images you sign with fuse-based secure boot vs UEFI
- [ ] UEFI key ownership (PK/KEK/db) and revocation (dbx)
- [ ] Production fusing and verification
- [ ] Safety partition boot verification

## Related

- [QCS6490 secure boot](../Qualcomm-QCS6490-Secure-Boot/)
- [NVIDIA Orin secure boot](../NVIDIA-Orin-Secure-Boot/)
- [Root of trust and fuses](../Security-Concepts/Root-of-Trust.md)
- [All chips compared](../README.md#secure-boot-across-chips)

## References

- Qualcomm Dragonwing docs, enable secure boot: https://dragonwingdocs.qualcomm.com/System/Security/enable-secure-boot
- RidgeRun, Dragonwing IQ-9075 secure boot (UEFI Secure Boot): https://developer.ridgerun.com/wiki/index.php/Qualcomm_Dragonwing_Technical_Guide/Security_Features/Secure_Boot

Diagram source: [diagram-sources](diagram-sources/)
