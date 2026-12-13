# Qualcomm QCS6490 secure boot (Dragon Q6A)

The QCS6490 is the Qualcomm IoT SoC on your Radxa Dragon Q6A. Its secure boot is publicly documented in the Qualcomm Linux / Dragonwing docs, so it is the best board to learn the Qualcomm method hands-on, with the same concepts as the automotive SA chips.

> [!WARNING]
> **Heads-up: how this content was made.** Written from **publicly available documents** (vendor product pages, public application notes, open-source documentation), linked under References, **with the help of Claude** (Anthropic's AI assistant). It is a high-level concept, not a vendor manual: check the original sources and your vendor documentation before relying on it.

> Written from public, high-level information. Add your project's details in your own words, and keep vendor NDA material (register names, fuse maps, key formats, internal tools) out of this public repository.

![Qualcomm QCS6490 secure boot (Dragon Q6A) flow](QCS6490_Secure_Boot_Chain.png)

## Boot flow in words

1. **Generate keys and sign images:** Root CA → attestation chain; SecTools v2 signs every firmware image with OEM ID / product ID and anti-rollback version
2. **Generate the fuse blower image:** Contains the SHA-384 of the OEM root certificate and the secure-boot enable bits
3. **Flash signed images, then blow fuses ⛔:** From now on PBL accepts only images whose chain ends at the fused hash
4. **Boot: PBL → XBL → TZ / hyp → UEFI:** Each stage verifies the next; optional UEFI Secure Boot verifies systemd-boot / UKI kernel
5. **Verify on the board:** Read secure-boot state and check that an unsigned image is refused (see the Dragon Q6A pages)

- **If a check fails:** Device stops in the boot chain; a wrongly fused board may be permanently unbootable
- **Lab rule:** Use only public example values (OEM ID `0x1`, product ID `0xabcd`) in notes; never commit real keys

## Key concepts

- **PK hash = SHA-384** of the OEM root certificate, stored in QFPROM (public docs)
- **SecTools v2** signs images and generates the fuse blower image
- **Staged enablement:** basic secure boot (authentication + OEM/product ID) first, then extras such as anti-rollback and image encryption
- **UEFI Secure Boot** for the Linux boot path is separate and not enabled by default

## How it differs

| Compared with | Difference |
|---|---|
| vs SA8155P / SA8295P | Same method, but documentation and tools are public for QCS6490; automotive parts are under NDA |
| vs Raspberry Pi 4 | Pi 4 has no OEM-fused secure boot chain for Linux (Pi 5 / CM4 add signed boot via OTP) |

## To add

- [ ] Record which public doc version you followed
- [ ] Decide: keep one Q6A unlocked for development, lock a second one
- [ ] Run verify_security.sh before and after

## Related

- [Dragon Q6A secure boot and APDP](../../02_Development-Boards/Dragon-Q6A-QCS6490/Secure-Boot-and-APDP/)
- [Dragon Q6A board page](../../02_Development-Boards/Dragon-Q6A-QCS6490/)
- [SA8255 secure boot](../Qualcomm-SA8255-Secure-Boot/)
- [All chips compared](../README.md#secure-boot-across-chips)

## References

- Qualcomm Dragonwing docs: enable secure boot https://dragonwingdocs.qualcomm.com/System/Security/enable-secure-boot · set the QFPROM fuses https://dragonwingdocs.qualcomm.com/System/Security/set-the-qfprom-fuses · sign and flash https://dragonwingdocs.qualcomm.com/System/Security/sign-and-flash-the-images

Diagram source: [diagram-sources](diagram-sources/)
