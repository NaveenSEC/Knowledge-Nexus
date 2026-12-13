# Qualcomm SA8155P secure boot

The SA8155P is Qualcomm's third-generation Snapdragon cockpit SoC (7 nm), used in many 2020–2025 cars to run the infotainment and the digital cluster on one chip, usually with a hypervisor hosting QNX and Android. Secure boot uses the same Qualcomm chain of trust as the newer SA8255/SA8295: a hash of the OEM root certificate in fuses, then each stage verifies the next.

> [!WARNING]
> **Heads-up: how this content was made.** Written from **publicly available documents** (vendor product pages, public application notes, open-source documentation), linked under References, **with the help of Claude** (Anthropic's AI assistant). It is a high-level concept, not a vendor manual: check the original sources and your vendor documentation before relying on it.

> Written from public, high-level information. Add your project's details in your own words, and keep vendor NDA material (register names, fuse maps, key formats, internal tools) out of this public repository.

![Qualcomm SA8155P secure boot flow](SA8155P_Secure_Boot_Chain.png)

## Boot flow in words

1. **Reset · PBL in mask ROM:** Primary boot loader reads the QFPROM fuses: secure-boot enable, OEM root-certificate hash, anti-rollback versions
2. **PBL verifies XBL:** X.509 certificate chain → root cert hash must match the fuse → signature over the hash table → hash of every segment
3. **XBL verifies the secure world and firmware:** QTEE (TrustZone), hypervisor, AOP / power firmware, DSP and other subsystem images; each is signed and version-checked
4. **Hypervisor and OS loaders verify the guests:** QNX IFS for cluster/host, Android boot images (Android Verified Boot), Linux images
5. **Guests run:** Android with AVB + dm-verity; QNX with signed IFS; keys stay in QTEE

- **If a check fails:** Boot stops; the device can only enter the emergency download mode (EDL), which on a secured device accepts only an OEM-signed programmer
- **Irreversible:** Blowing the secure-boot and root-hash fuses is permanent ⛔: from then on only images signed with the matching OEM key boot

## Key concepts

- **Root of trust:** QFPROM fuses with the secure-boot enable bits and the hash of the OEM root certificate
- **PBL → XBL → QTEE / hypervisor → OS:** every stage checks an X.509 chain, a signed hash table and per-segment hashes
- **Anti-rollback:** version fuses stop older signed images from booting
- **Hypervisor era:** one SoC, several VMs (QNX host for cluster, Android guest for IVI); each VM image is verified before it starts
- **EDL protection:** on a secured device the download mode only runs an OEM-signed programmer
- **Debug:** debug-disable fuses + signed debug policy, as on [SA8255 secure JTAG](../Qualcomm-SA8255-Secure-JTAG/)

## How it differs

| Compared with | Difference |
|---|---|
| vs SA8255 / SA8295 (Gen 4) | Same secure-boot architecture; newer chips add more CPU/GPU/NPU, more displays and newer crypto/storage engines |
| vs QCS6490 (IoT) | QCS6490 is an IoT part with public Qualcomm Linux docs; SA8155P software and tools are under automotive NDA |

## To add

- [ ] Image list of your SA8155P release and which stage verifies which (own words)
- [ ] Hypervisor configuration: which VM images are verified by whom
- [ ] Production fusing procedure and test
- [ ] EDL / service-mode policy for workshops

## Related

- [Secure boot concept + Qualcomm generations](../Security-Concepts/Secure-Boot.md)
- [SA8255 secure boot](../Qualcomm-SA8255-Secure-Boot/)
- [QTEE](../../04_Hardware-Security-Module/QTEE/)
- [Automotive IVI unit architecture](../../17_Automotive-IVI-Unit/01-Architecture.md)
- [All chips compared](../README.md#secure-boot-across-chips)

## References

- Qualcomm, *Secure Boot and Image Authentication* technical overview (public white paper): https://www.qualcomm.com/content/dam/qcomm-martech/dm-assets/documents/secure-boot-and-image-authentication.pdf

Diagram source: [diagram-sources](diagram-sources/)
