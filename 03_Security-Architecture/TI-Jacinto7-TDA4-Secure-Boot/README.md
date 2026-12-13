# TI Jacinto 7 (TDA4) secure boot

TI's Jacinto 7 processors (TDA4x for ADAS and surround view, DRA8x for gateways) combine Cortex-A72, Cortex-R5F, DSPs and accelerators. Security is managed by a security subsystem running **TIFS** (TI Foundational Security). Devices come as GP (no security), **HS-FS** (field securable, keys not yet programmed) or **HS-SE** (security enforced, customer keys in OTP).

> [!WARNING]
> **Heads-up: how this content was made.** Written from **publicly available documents** (vendor product pages, public application notes, open-source documentation), linked under References, **with the help of Claude** (Anthropic's AI assistant). It is a high-level concept, not a vendor manual: check the original sources and your vendor documentation before relying on it.

> Written from public, high-level information. Add your project's details in your own words, and keep vendor NDA material (register names, fuse maps, key formats, internal tools) out of this public repository.

![TI Jacinto 7 (TDA4) secure boot flow](Jacinto7_Secure_Boot_Flow.png)

## Boot flow in words

1. **Provision keys (factory):** OTP Keywriter programs the customer root key hash and encryption key: HS-FS becomes HS-SE ⛔
2. **Reset · ROM verifies SBL and TIFS:** Images carry an X.509 certificate with hash and signature; ROM checks it against the OTP key
3. **SBL verifies the next images:** Real-time (R5F) firmware, TF-A / OP-TEE / U-Boot for the A72, each signed (optionally encrypted)
4. **Policies enforced:** Firewalls engaged, JTAG locked on HS-SE
5. **Runtime:** TIFS provides secure services; debug re-opened only via TISCI API or a signed JTAG certificate

- **If a check fails:** ROM / SBL refuses the image; nothing unsigned runs on an HS-SE device
- **Development path:** Develop on GP; security work on HS-SE-TIDK devices (TI dummy keys); TIDK devices can never be production devices

## Key concepts

- **Device types:** GP, HS-FS, HS-SE (and HS-SE-TIDK for development)
- **Keywriter:** programs customer keys into OTP eFuses
- **X.509-certificate boot:** each image is wrapped with a certificate the ROM verifies
- **JTAG unlock:** via TIFS TISCI API or a signed JTAG certificate

## How it differs

| Compared with | Difference |
|---|---|
| vs NXP i.MX | Similar fused-key ROM verification; TI wraps images in X.509 certificates and has an explicit HS-FS → HS-SE step |
| vs NVIDIA Orin | Both ADAS SoCs; Orin uses BootROM → MB1 → MB2 → UEFI with PKC + SBK fuses |

## To add

- [ ] Device type in each phase (GP → TIDK → HS-SE)
- [ ] Keywriter process in production
- [ ] Image signing and encryption keys
- [ ] JTAG unlock procedure and approvals

## Related

- [NVIDIA Orin secure boot](../NVIDIA-Orin-Secure-Boot/)
- [Secure JTAG concept](../Security-Concepts/Secure-JTAG.md)
- [Cameras and radar hardware](../../17_Automotive-IVI-Unit/01-Architecture.md#113-cameras-and-radar-adas-surround-view-driver-monitoring-dms)
- [All chips compared](../README.md#secure-boot-across-chips)

## References

- TI SPRAD04, Jacinto7 High Security Device Development: https://www.ti.com/lit/pdf/SPRAD04
- TI SPRUJC1, JTAG unlock on HS-SE: https://ti.com/lit/pdf/SPRUJC1
- TI SPRY339, Security enablers on Jacinto 7: https://ti.com/lit/SPRY339

Diagram source: [diagram-sources](diagram-sources/)
