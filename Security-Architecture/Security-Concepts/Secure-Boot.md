# Secure Boot

Secure boot makes a device run only software that its maker authorised. Each stage of the boot checks the signature of the next stage before running it, starting from code that can't be changed.

## The concept (any chip)

- **Root of trust:** immutable code in ROM plus a fingerprint (hash) of the maker's public key in one-time-programmable fuses
- **Chain of trust:** ROM → first boot loader → later boot loaders → TEE / hypervisor → OS; each link verifies the next
- **Signed images:** each image carries a signature over its hashes, plus a certificate chain ending at the root of trust
- **Anti-rollback:** a version number in the image is compared with a counter in fuses, so old, vulnerable images are refused
- **Binding:** images can be tied to one manufacturer, one product, or even one device's serial number
- **Enforcement:** blowing the "secure boot enable" fuse is permanent; from then on unsigned images do not boot

## How Qualcomm's secure boot changed across generations

![Qualcomm secure boot generations](Qualcomm_Secure_Boot_Generations.png)

| | Earlier design ([whitepaper v1.0, 2017](https://qualcomm.com/documents/secure-boot-and-image-authentication-technical-overview)) | v2 design ([whitepaper v2.0, 2019](https://qualcomm.com/documents/secure-boot-and-image-authentication-technical-overview-v20)) | Latest design ([whitepaper v3.0, 2024](https://www.qualcomm.com/content/dam/qcomm-martech/dm-assets/documents/secure-boot-and-image-authentication.pdf)) |
|---|---|---|---|
| **What PBL (ROM) loads** | A boot loader chain that later loads the TEE | Two images: **XBL_SEC** (EL3, boots the TEE, isolates TrustZone memory) and **XBL** (EL1, boots the rich OS side) | Two images: the **TME runtime** and **XBL-SC**, which replaces XBL and XBL_SEC and runs in monitor mode |
| **Root of trust** | PBL + fuses | PBL + fuses | **Trust Management Engine (TME)**: SoC root of trust, fuse configuration, hardware-backed key management |
| **Signature algorithm** | RSA PKCS#1 v1.5 | RSA-PSS; ECDSA P-384 on a limited set of devices | ECDSA P-384 on new devices |
| **Where metadata lives** | Leaf certificate's OU fields | Its own field in the image's hash segment | Its own field (signed image format MBN v6 / v7) |
| **Metadata fields** | (in certificate fields) | SW ID, HW ID, OEM ID, debug capability, serial-number binding, anti-rollback version | Adds debug lock, development lifecycle, OEM product ID, up to 12 HW versions, OEM root certificate hash |
| **Certificate chain** | 3 certificates recommended | 2 or 3 | 2 recommended minimum (allows an offline root CA); 3 still supported |
| **Why it changed** | — | Shorter chain to the TEE: a compromised REE boot loader can't reach TEE data | A dedicated security engine owns keys and fuses, protected even if TEE or hypervisor is breached |

In every generation, images can be **double-signed**: the Qualcomm signature is checked against a value in ROM and the OEM signature against the hash in fuses.

## Qualcomm automotive chips

The automotive SoCs below are the ones most often met in cockpit and ADAS projects. Public sources rarely say which security generation each chip uses; that is in Qualcomm's SecTools and chip security guides, available to licensed customers. Fill in the **Your notes** column from those, in your own words, and keep NDA details out of this public repository.

| Chip | Platform (public) | Public security notes | Secure boot generation | Your notes |
|---|---|---|---|---|
| SA8155P | Snapdragon Automotive Cockpit (Gen 3) | TrustZone, hypervisor-based cockpit | Check SecTools docs | |
| SA8195P | Snapdragon Automotive Cockpit (Gen 3, premium) | — | Check SecTools docs | |
| SA8295P | Snapdragon Automotive Cockpit (Gen 4) | — | Check SecTools docs | |
| SA8255P | Automotive infotainment SoC, **Lemans family** | Same hardware as SA8775P / QCS9100, but clocks, regulators and interconnects are managed by a **firmware VM via SCMI**, so more of the platform sits inside the verified firmware | Check SecTools docs | See [SA8255 secure boot](../Qualcomm-SA8255-Secure-Boot/) |
| SA8775P | Snapdragon Ride Flex, **Lemans family** | Its IoT sibling QCS9100 has public secure-boot docs (SecTools v2, QFPROM fuses, debug policy, UEFI secure boot for Linux) | Check SecTools docs | |
| SA8540P / SA8650P | Snapdragon Ride (ADAS) | — | Check SecTools docs | |

All of these were listed as affected by CVE-2024-45555, a boot-verification issue in the automotive OS platform: an already-verified image could be overwritten after the check. Keeping images protected **after** verification matters as much as the check itself.

## What to check on a new chip

- [ ] Which design generation (v2 or v3 with TME) and which signed-image format (MBN version)
- [ ] Signature algorithm and key size the PBL accepts
- [ ] Which images are double-signed (Qualcomm + OEM)
- [ ] Anti-rollback: which images have version fuses, and how many increments exist
- [ ] How the OS stage is verified (Android Verified Boot, UEFI secure boot, QNX / hypervisor images)
- [ ] The production fusing sequence and how a secure part is reflashed (validated image programming)

## Sources

- [Secure Boot and Image Authentication, Technical Overview (latest, v3.0, 2024)](https://www.qualcomm.com/content/dam/qcomm-martech/dm-assets/documents/secure-boot-and-image-authentication.pdf), Qualcomm
- [Secure Boot and Image Authentication, Technical Overview v2.0](https://qualcomm.com/documents/secure-boot-and-image-authentication-technical-overview-v20), Qualcomm, 2019
- [Secure Boot and Image Authentication, Technical Overview v1.0](https://qualcomm.com/documents/secure-boot-and-image-authentication-technical-overview), Qualcomm, published January 2017
- [Qualcomm product security technical resources](https://www.qualcomm.com/company/product-security/technical-resources) (list of whitepapers and dates)
- [Dragonwing: Enable secure boot](https://dragonwingdocs.qualcomm.com/System/Security/enable-secure-boot) and [Sign and flash the images](https://dragonwingdocs.qualcomm.com/System/Security/sign-and-flash-the-images), Qualcomm (IoT chips, incl. QCS9100 of the Lemans family)
- [Dragonwing: Set the QFPROM fuses](https://dragonwingdocs.qualcomm.com/System/Security/set-the-qfprom-fuses), Qualcomm
- [Dragonwing: Debug Qualcomm TEE and secure devices](https://dragonwingdocs.qualcomm.com/System/Security/debug-qualcomm-tee-and-secure-devices), Qualcomm
- [The hidden JTAG in your Qualcomm/Snapdragon device's USB port](https://www.linaro.org/blog/hidden-jtag-qualcomm-snapdragon-usb/), Linaro
- [Linux kernel discussion: SA8255P as a Lemans family SoC](https://lkml.iu.edu/2605.0/06892.html), LKML
- [CVE-2024-45555](https://vulnerability.circl.lu/vuln/cve-2024-45555) (boot verification issue listing the affected automotive SoCs)
