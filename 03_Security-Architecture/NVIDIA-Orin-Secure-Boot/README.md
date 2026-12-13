# NVIDIA Orin secure boot

NVIDIA Orin powers many ADAS / automated-driving computers (DRIVE AGX Orin) and robotics boards (Jetson Orin). Public Jetson documentation describes its secure boot: the on-die BootROM authenticates the boot components with PKC keys whose hash is in fuses, optionally decrypting them with a Secure Boot Key (SBK). DRIVE OS uses the same SoC mechanisms with its own tooling.

> [!WARNING]
> **Heads-up: how this content was made.** Written from **publicly available documents** (vendor product pages, public application notes, open-source documentation), linked under References, **with the help of Claude** (Anthropic's AI assistant). It is a high-level concept, not a vendor manual: check the original sources and your vendor documentation before relying on it.

> Written from public, high-level information. Add your project's details in your own words, and keep vendor NDA material (register names, fuse maps, key formats, internal tools) out of this public repository.

![NVIDIA Orin secure boot flow](Orin_Secure_Boot_Flow.png)

## Boot flow in words

1. **Prepare keys and fuses:** PKC key pair (RSA-3K, ECDSA P-256 / P-521), optional SBK (AES) and OEM K1/K2; burn fuses with the factory provisioning tool ⛔
2. **Reset · BootROM verifies BCT and MB1:** Public key checked against the fused SHA-512 hash; images decrypted with SBK if used
3. **MB1 → MB2 verify the next stages:** Firmware for BPMP and other processors, TF-A BL31, OP-TEE
4. **UEFI and UEFI Secure Boot:** UEFI verifies kernel, initrd and DTB (PK / KEK / db); optional payload encryption via OP-TEE
5. **OS runs:** OP-TEE trusted apps use keys from the EKB (encrypted key blob) unlocked with OEM K1/K2

- **If a check fails:** Boot stops; revoked PKC keys (extra fused hashes) refuse old signatures
- **Revocation:** Additional fused public-key hashes allow switching to a backup key if one is compromised

## Key concepts

- **PKC:** RSA-3K / ECDSA P-256 / P-521 signing keys; SHA-512 hash fused
- **SBK:** AES key to encrypt boot components (SBK + PKC mode)
- **OEM K1/K2 and EKB:** keys for OP-TEE secure storage
- **FSKP:** Factory Secure Key Provisioning tool replaces the older odmfuse.sh

## How it differs

| Compared with | Difference |
|---|---|
| vs Qualcomm SA8775P | Both fuse a public-key hash and end in UEFI Secure Boot; stage names differ (MB1/MB2 vs PBL/XBL) |
| vs TI Jacinto 7 | TI uses X.509-wrapped images and an HS-FS → HS-SE keywriter step |

## To add

- [ ] Which PKC algorithm and key custody (HSM)
- [ ] Use of SBK encryption
- [ ] EKB contents and OEM K1/K2 handling
- [ ] Revocation and recovery plan

## Related

- [Qualcomm SA8775P secure boot](../Qualcomm-SA8775P-Secure-Boot/)
- [TI Jacinto 7 secure boot](../TI-Jacinto7-TDA4-Secure-Boot/)
- [OP-TEE](../../04_Hardware-Security-Module/OP-TEE/)
- [All chips compared](../README.md#secure-boot-across-chips)

## References

- NVIDIA Jetson Linux, Secure Boot (Orin): https://docs.nvidia.com/jetson/archives/r36.4/DeveloperGuide/SD/Security/SecureBoot.html
- NVIDIA Jetson Linux, Security keys list: https://docs.nvidia.com/jetson/archives/r39.2/DeveloperGuide/SD/Security/KeyList.html

Diagram source: [diagram-sources](diagram-sources/)
