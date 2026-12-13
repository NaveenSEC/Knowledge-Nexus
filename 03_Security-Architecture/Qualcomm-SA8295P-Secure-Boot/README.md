# Qualcomm SA8295P secure boot

The SA8295P is the premium fourth-generation Snapdragon cockpit SoC (5 nm). It drives several displays, voice and AI features, and is reported in many current cars (for example, Indian press reports it in Mahindra's BE 6 / XEV 9e). Secure boot follows the Qualcomm chain of trust; the difference to older parts is mostly *how much* is verified: many VMs, many firmware images and encrypted storage.

> [!WARNING]
> **Heads-up: how this content was made.** Written from **publicly available documents** (vendor product pages, public application notes, open-source documentation), linked under References, **with the help of Claude** (Anthropic's AI assistant). It is a high-level concept, not a vendor manual: check the original sources and your vendor documentation before relying on it.

> Written from public, high-level information. Add your project's details in your own words, and keep vendor NDA material (register names, fuse maps, key formats, internal tools) out of this public repository.

![Qualcomm SA8295P secure boot flow](SA8295P_Secure_Boot_Chain.png)

## Boot flow in words

1. **Reset · PBL in mask ROM:** Reads fuses: secure-boot enable, OEM root-cert hash, anti-rollback, debug-disable
2. **PBL verifies XBL:** Certificate chain anchored in the fused hash; signed hash table; per-segment hashes
3. **XBL verifies QTEE, hypervisor and subsystem firmware:** Secure world, hypervisor, GPU/NPU/DSP/audio/display firmware, each signed and versioned
4. **Hypervisor starts verified VMs:** QNX host (cluster, rear camera) first; Android Automotive guest with Android Verified Boot; optional Linux guest
5. **Runtime protection:** QTEE holds keys; inline crypto engine encrypts UFS user data; dm-verity keeps system partitions read-only

- **If a check fails:** Stop the boot (or the failing VM); fall back to the other A/B slot if available; secured EDL only
- **Keys and boot state:** Keys sealed in QTEE are released only when the device booted in its secure production state

## Key concepts

- **Same root of trust:** fused OEM root-certificate hash + PBL in ROM
- **More images to sign:** hypervisor, many VMs and dozens of firmware images; signing must be automated in the build
- **Per-VM verification:** a compromised Android guest must not be able to start unsigned code in the QNX host
- **Storage encryption:** inline crypto engine (ICE) for UFS with keys from the secure world
- **A/B slots and anti-rollback** for OTA (see [OTA page](../../17_Automotive-IVI-Unit/02-OTA.md))

## How it differs

| Compared with | Difference |
|---|---|
| vs SA8155P (Gen 3) | Same chain; Gen 4 adds more compute, displays and security engines, and is used with newer QNX/Android releases |
| vs SA8775P | SA8775P targets cockpit + ADAS (mixed criticality); SA8295P is cockpit-focused |

## To add

- [ ] Signing pipeline for all images (who signs, which HSM, approval)
- [ ] VM start order and which loader verifies each VM
- [ ] Key provisioning and sealing policy
- [ ] Field-return debug process

## Related

- [SA8255 secure boot](../Qualcomm-SA8255-Secure-Boot/)
- [SA8155P secure boot](../Qualcomm-SA8155P-Secure-Boot/)
- [IVI unit security](../../17_Automotive-IVI-Unit/03-Security.md)
- [Android](../../05_Operating-System/Android/)
- [All chips compared](../README.md#secure-boot-across-chips)

## References

- Qualcomm secure boot white paper: https://www.qualcomm.com/content/dam/qcomm-martech/dm-assets/documents/secure-boot-and-image-authentication.pdf
- Qualcomm press release on Mahindra (Snapdragon Cockpit): https://www.qualcomm.com/news/releases/2025/01/qualcomm-s-snapdragon-digital-chassis-solutions-power-mahindra-s

Diagram source: [diagram-sources](diagram-sources/)
