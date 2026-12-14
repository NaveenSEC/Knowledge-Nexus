# Root of Trust and Fuses

Everything in secure boot and secure debug rests on a small set of things an attacker can't change: code in ROM and values in one-time-programmable fuses. Newer Qualcomm chips add a dedicated security engine, the TME.

## The concept (any chip)

- **Immutable code:** the first boot code is in mask ROM and can't be updated
- **One-time-programmable fuses:** store the hash of the OEM root key, the secure-boot enable bit, anti-rollback counters, debug-disable bits and lock bits
- **Write-locking:** after provisioning, lock bits stop anyone changing those fuse regions again
- **Key hierarchy:** hardware keys derived inside the chip and never exposed; software sees only handles or wrapped keys

> [!WARNING]
> **Heads-up: how this content was made.** Written from public documents **with the help of Claude** (Anthropic's AI assistant). No fuse maps or key formats from NDA documents. ⛔ marks irreversible steps.

### What sits in OTP and who reads it

```mermaid
flowchart TB
    subgraph OTP["OTP / eFuse array"]
        RK["Root-key hash(es)<br/>+ revocation bits"]
        SB["Secure-boot enable ⛔"]
        ARB["Anti-rollback fields<br/>(thermometer bits)"]
        DBG["Debug-disable bits per domain ⛔"]
        ID["OEM ID / product ID"]
        HUK["Hardware unique key<br/>(read-blocked, only to crypto engine)"]
        LCK["Write-lock / read-lock bits ⛔"]
    end
    ROM["Boot ROM"] --> RK & SB & ARB & ID
    DAP["Debug access port logic"] --> DBG
    CE["Crypto engine / HSM / TME"] --> HUK
    CE --> KDF["Derived keys:<br/>storage key, RPMB key,<br/>attestation key"]
```

### Key revocation / rotation flow

```mermaid
flowchart LR
    A["Key 0 compromised"] --> B["Sign new images with key 1<br/>(hash already in OTP slot 1)"]
    B --> C["Field update delivers key-1 images"]
    C --> D["After all ECUs updated:<br/>blow revoke bit for key 0 ⛔"]
    D --> E["ROM now rejects key-0 images"]
```

Plan several root-key slots from the start; a single slot means no recovery from a key compromise.

## How it works on Qualcomm chips

- **QFPROM** is Qualcomm's fuse block. Blowing a fuse is a one-time operation that can't be undone.
- **Root key hash:** the hash of the OEM root certificate is blown into QFPROM and becomes the primary root of trust. The Qualcomm root is checked against a value in ROM.
- **Two-stage enablement** in Qualcomm's public guide:
    1. *Basic secure boot:* image authentication + OEM ID + model ID
    2. *Complete secure boot:* adds debug disable, anti-rollback, and write-permission disable for the fuse regions
- **After enabling,** the device expects images to be flashed with validated image programming (VIP).
- **OEM ID:** issued by Qualcomm for its signing services; 0 can be used when you sign yourself.
- **Trust Management Engine (TME):** on the latest secure-boot design, the TME is the SoC's root of trust. It manages fuse-based configuration, provides hardware-backed key management, and assigns initial hardware resources. It is loaded by the PBL alongside XBL-SC.

## How it differs across generations

| | Earlier design ([v1.0](https://qualcomm.com/documents/secure-boot-and-image-authentication-technical-overview)) | v2 design ([v2.0](https://qualcomm.com/documents/secure-boot-and-image-authentication-technical-overview-v20)) | Latest design ([v3.0](https://www.qualcomm.com/content/dam/qcomm-martech/dm-assets/documents/secure-boot-and-image-authentication.pdf)) |
|---|---|---|---|
| Root of trust | PBL + QFPROM | PBL + QFPROM; XBL_SEC sets up the TEE first | **TME** + PBL + QFPROM |
| Who manages fuses and keys at runtime | TEE | TEE | TME, isolated from TEE and hypervisor |
| Effect of a TEE or hypervisor breach | Keys at risk | Keys at risk | Keys controlled by TME stay protected |

## Qualcomm automotive chips

The automotive SoCs below are the ones most often met in cockpit and ADAS projects. Public sources rarely say which security generation each chip uses; that is in Qualcomm's SecTools and chip security guides, available to licensed customers. Fill in the **Your notes** column from those, in your own words, and keep NDA details out of this public repository.

| Chip | Public notes | TME present? | Your notes |
|---|---|---|---|
| SA8155P | — | Check docs | |
| SA8195P | — | Check docs | |
| SA8295P | — | Check docs | |
| SA8255P | Lemans family; firmware VM manages platform resources | Check docs | |
| SA8775P | Lemans family; QFPROM fuse tables for its IoT sibling QCS9100 are public | Check docs | |
| SA8540P / SA8650P | — | Check docs | |

## What to check on a new chip

- [ ] QFPROM map: root key hash slots, secure-boot, anti-rollback, debug and lock regions
- [ ] Whether more than one root key hash can be fused (key rotation or revocation)
- [ ] Whether the chip has a TME and what it controls
- [ ] Production fusing procedure, and how a fused part is verified
- [ ] What happens if fusing is interrupted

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
