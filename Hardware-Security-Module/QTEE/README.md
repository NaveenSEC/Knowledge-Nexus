# QTEE (Qualcomm Trusted Execution Environment)

**QTEE** is Qualcomm's trusted OS in the TrustZone secure world of Snapdragon platforms (phones, Snapdragon Ride/cockpit automotive SoCs such as SA8255P/SA8775P, IoT SoCs such as the QCS6490 on the Dragon Q6A). It is loaded and verified in Qualcomm's secure boot chain, and hosts the trusted applications behind Android Keystore/KeyMint, DRM, biometrics and Qualcomm Linux security services.

![QTEE architecture](QTEE_Architecture.png)

## Where QTEE sits in the boot chain

| Stage | Image | Verified by | Notes |
|---|---|---|---|
| 1 | **PBL** (boot ROM) | — (immutable) | Root of trust: compares the OEM root-certificate hash with **QFPROM** fuses |
| 2 | **XBL** (+ XBL_SEC on newer chips) | PBL | DDR init, loads the rest |
| 3 | **TZ = QTEE**, hypervisor (QHEE / Gunyah), devcfg, AOP ... | XBL | QTEE initialises the secure world, applies the **debug policy (APDP)** |
| 4 | UEFI / ABL | XBL | Verifies the HLOS: Android Verified Boot, or UEFI Secure Boot on Linux |
| 5 | HLOS | UEFI/ABL | Linux / Android / QNX in the normal world |

Detailed flow for one chip: [Dragon Q6A Secure Boot](../../Development-Boards/Dragon-Q6A-QCS6490/Secure-Boot-and-APDP/Secure-Boot-Flow.md). Generations across Qualcomm chips: [Security Concepts: Secure Boot](../../Security-Architecture/Security-Concepts/Secure-Boot.md).

## How the normal world talks to QTEE

| Interface | Era | Notes |
|---|---|---|
| **QSEECom** (`/dev/qseecom`) | Older Android kernels | Load/send commands to "secure apps"; listener services for file I/O |
| **SMCInvoke** | Newer platforms | Object-capability model (**Mink**): the normal world holds references to secure objects and invokes methods on them |
| **QCOMTEE** driver (`/dev/tee*`) | Qualcomm Linux / upstream Linux TEE subsystem | Exposes QTEE through the standard Linux TEE interface, used with the Mink/GP client libraries and `qteesupplicant` |

## QTEE vs OP-TEE

| | QTEE | OP-TEE |
|---|---|---|
| Source | Closed, Qualcomm | Open source (BSD-2) |
| Who signs the trusted OS | Qualcomm/OEM chain (part of SoC secure boot) | Whoever builds the image |
| Trusted apps | Signed in the Qualcomm/OEM chain; OEM TA development needs Qualcomm tools/licences | Anyone can build and sign TAs with their own key |
| APIs | Mink object model, GlobalPlatform-compatible client API on Qualcomm Linux | GlobalPlatform Client + Internal Core API |
| Secure storage | SFS (secure file system), RPMB | REE FS, RPMB |
| Platforms | Snapdragon only | Many Arm SoCs, QEMU, Raspberry Pi 3 (dev only) |
| Debug | Closed by fuses; re-opened per device with a signed **APDP** | Platform-dependent |

## Security considerations

- QTEE trusted apps have historically been a high-value research target (several public CVEs in secure-world apps). **Keep firmware updated**, since QTEE and TA fixes come in Qualcomm security bulletins.
- On a **fused, production** device, secure debug is closed; an APDP re-enables it only for one serial number.
- Opening debug (APDP with JTAG) can change hardware-key-derived secrets, so secure storage may become unreadable.
- RPMB provisioning is **permanent**. Never do it on an unfused development board ([Qualcomm warning](../../Development-Boards/Dragon-Q6A-QCS6490/Secure-Boot-and-APDP/Feature-Verification.md)).

## Hands-on (Dragon Q6A)

- [Feature verification](../../Development-Boards/Dragon-Q6A-QCS6490/Secure-Boot-and-APDP/Feature-Verification.md): `/dev/tee0`, `qteesupplicant`, RPMB status, `verify_security.sh`.
- [APDP debug policy flow](../../Development-Boards/Dragon-Q6A-QCS6490/Secure-Boot-and-APDP/APDP-Debug-Policy-Flow.md).
- [Home Lab guide 6](../../Development-Boards/Home-Lab/06-Dragon-Q6A.md): Radxa OS vs Qualcomm Linux.

## References

- Qualcomm Dragonwing / Qualcomm Linux security guides: https://dragonwingdocs.qualcomm.com/ (System → Security)
- Qualcomm product security (bulletins): https://www.qualcomm.com/company/product-security
- Gunyah hypervisor (open source): https://github.com/quic/gunyah-hypervisor
