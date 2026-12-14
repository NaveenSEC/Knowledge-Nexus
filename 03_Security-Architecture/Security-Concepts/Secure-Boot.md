# Secure Boot

> [!WARNING]
> **Heads-up: how this content was made.** Written from public documents (Qualcomm whitepapers, Arm/TF-A, Android AVB, NXP public notes) **with the help of Claude** (Anthropic's AI assistant). No NDA content: fuse maps, key formats and internal profiles stay out. ⛔ marks irreversible steps.

Secure boot makes a device run only software that its maker authorised. Each stage of the boot checks the signature of the next stage before running it, starting from code that can't be changed.

## The concept (any chip)

- **Root of trust:** immutable code in ROM plus a fingerprint (hash) of the maker's public key in one-time-programmable fuses
- **Chain of trust:** ROM → first boot loader → later boot loaders → TEE / hypervisor → OS; each link verifies the next
- **Signed images:** each image carries a signature over its hashes, plus a certificate chain ending at the root of trust
- **Anti-rollback:** a version number in the image is compared with a counter in fuses, so old, vulnerable images are refused
- **Binding:** images can be tied to one manufacturer, one product, or even one device's serial number
- **Enforcement:** blowing the "secure boot enable" fuse is permanent; from then on unsigned images do not boot

## Flow 1: chain of trust, stage by stage

```mermaid
flowchart LR
    PWR([Power-on reset]) --> ROM["Boot ROM (immutable)<br/>reads fuses: SB enable,<br/>root-key hash, ARB counters"]
    ROM -->|"verify sig + SVN"| BL1["1st-stage loader<br/>(PBL→XBL / BL2 / SBL)"]
    BL1 -->|"verify"| TEE["Secure monitor + TEE<br/>(BL31 + OP-TEE / QTEE)"]
    BL1 -->|"verify"| HYP["Hypervisor<br/>(QNX / Gunyah / Xen)"]
    HYP -->|"verify"| OS["OS kernels<br/>(QNX IFS, Linux, Android boot.img)"]
    OS -->|"dm-verity / AVB hashtree"| FS["Root file systems<br/>(verified on read)"]
    HSM["HSM / TME<br/>(keys, crypto, counters)"] -.-> ROM
    HSM -.-> BL1
```

## Flow 2: what happens inside one verification step

```mermaid
flowchart TB
    S([Stage N wants to start stage N+1]) --> L["Load image + signed header/metadata<br/>into protected RAM (not executable yet)"]
    L --> K["Check certificate chain:<br/>hash(root public key) == fuse value"]
    K -- mismatch --> X["Fail: recovery / download mode,<br/>log + DTC"]
    K -- ok --> R{"Root key revoked?<br/>(revocation fuse / list)"}
    R -- yes --> X
    R -- no --> M["Check metadata bindings:<br/>HW ID, OEM ID, product ID,<br/>serial (if debug image), lifecycle"]
    M -- mismatch --> X
    M -- ok --> H["Hash image (SHA-256/384)<br/>compare with signed hash table"]
    H -- mismatch --> X
    H -- ok --> V{"image.SVN ≥ ARB counter?"}
    V -- no --> X
    V -- yes --> G["Double-check result<br/>(glitch hardening)"]
    G --> P["Lock image memory (MPU / SMMU / XPU),<br/>so it can't be changed after the check"]
    P --> J["Jump to stage N+1<br/>(never re-read from external flash)"]
    J --> C{"Commit policy reached?<br/>(booted OK)"}
    C -- yes --> U["Raise ARB counter if SVN higher<br/>(see anti-rollback page)"]
```

The "lock after verify" step is the lesson from CVE-2024-45555 (image overwritten after verification).

## Flow 3: provisioning (factory) → enforcement

```mermaid
sequenceDiagram
    participant F as Factory station (HSM-backed)
    participant D as Device (open part)
    F->>D: Flash signed images (test that they boot while still open)
    F->>D: Program root-key hash into OTP ⛔
    F->>D: Program OEM ID / product ID / anti-rollback start values ⛔
    D-->>F: Read back + verify fuse values
    F->>D: Boot test with signed images (still not enforced)
    F->>D: Blow "secure boot enable" ⛔
    F->>D: Close debug (see Secure JTAG) ⛔ and write-lock fuse regions ⛔
    D-->>F: Reboot: unsigned test image must FAIL, signed must PASS (negative + positive test)
    F->>F: Log serial, fuse state, result (traceability)
```

## Anti-rollback and secure flashing

Where the counter lives (OTP thermometer bits, RPMB, HSM monotonic counters, TF-A/TF-M NV counters) and how it is updated power-fail-safe: [Anti-rollback storage](../Secure-Flashing/Anti-Rollback-Storage.md). How images get onto the ECU: [Secure flashing](../Secure-Flashing/README.md). Which regulation requires what: [Regulations mapping](Regulations-Mapping.md#31-secure-boot).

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
