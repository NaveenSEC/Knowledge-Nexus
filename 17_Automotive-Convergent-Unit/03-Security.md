# 3. Security of the convergent unit

[← Automotive Convergent Unit](README.md)

> [!WARNING]
> **Heads-up: how this content was made.** Gathered from **publicly available documents** (UN R155 Annex 5, ISO/SAE 21434 overviews, QNX, Android and AUTOSAR public security documentation) **with the help of Claude**. It is a generic reference, not any OEM's design. Run your own TARA for a real product.

The convergent unit is the most **exposed** ECU in the car: it has Bluetooth, Wi-Fi, USB, apps, a browser, voice assistant and a path to the cloud, and at the same time it draws safety-relevant telltales and may run ADAS. The design goal is: **a full compromise of Android must not affect the cluster, ADAS or the vehicle buses.**

## 3.1 Trust boundaries

```mermaid
flowchart LR
    subgraph EXT["Untrusted outside"]
        direction TB
        BT["Bluetooth / Wi-Fi"]
        USB["USB, SD, phone projection"]
        APP["Third-party apps,<br/>web, media files"]
        CELL["Cellular / cloud via TCU"]
    end
    subgraph AND["Android guest (QM): ASSUME COMPROMISED"]
        A1["Apps, media codecs,<br/>browsers, voice"]
    end
    subgraph QNXH["QNX host (ASIL B): cluster, RVC, vehicle server"]
        Q1["Allow-listed vehicle API"]
    end
    subgraph HYP["QNX Hypervisor (ASIL D)<br/>+ SMMU + TrustZone"]
        H1["Isolation, scheduling,<br/>memory and DMA partitioning"]
    end
    subgraph MCU["Safety MCU (AUTOSAR) + HSM"]
        M1["Plausibility checks,<br/>SecOC, gateway rules"]
    end
    BUS["CAN-FD / Ethernet to<br/>brakes, steering, powertrain"]
    EXT -- "boundary 1" --> AND
    AND -- "boundary 2: virtio, vsock" --> QNXH
    QNXH -- "boundary 3: SPI / IPC" --> MCU
    MCU -- "boundary 4: SecOC, firewall" --> BUS
    HYP -.- AND
    HYP -.- QNXH
    style AND fill:#f8d7da,stroke:#c00
    style BUS fill:#d4edda,stroke:#2a7
```

## 3.2 Main threats (TARA examples)

| # | Threat scenario | Attack path | Impact | Main controls |
|---|---|---|---|---|
| T1 | Remote code execution in Android via a malicious media file, browser or Bluetooth stack bug | BT / Wi-Fi / app | Privacy, then pivot to the vehicle | Android sandbox + SELinux, patched monthly, **hypervisor isolation**, no direct bus access |
| T2 | Android → vehicle bus pivot (Jeep 2015-style) | Compromised IVI sends CAN frames | **Safety**: steering, brakes | No CAN controller in the Android VM; vehicle server **allow-list**; MCU plausibility checks; **SecOC** on safety PDUs; gateway firewall |
| T3 | VM escape through a virtio device bug | Malformed virtio requests | Control of the host | Minimal virtio backends, fuzzed; backends run as unprivileged QNX processes with **secpol** least privilege; SMMU stops DMA attacks |
| T4 | Fake OTA package | Backend, TCU or MITM | Persistent malware in many cars | Uptane-signed metadata, end-to-end signature checks, anti-rollback ([OTA page](02-OTA.md)) |
| T5 | Cluster shows wrong speed / hides warnings | Compromised rendering, GPU sharing | Safety | Cluster on QNX host with **safety monitor** (CRC check of displayed telltales), GPU priority/partitioning, fallback telltales from safety island |
| T6 | Denial of service: Android hogs CPU/GPU/memory | Bug or malware | Cluster freezes | Hypervisor **CPU/GPU budgets**, adaptive partitioning, watchdog by MCU |
| T7 | Physical: JTAG/UART, flash dump, chip-off | Workshop, stolen car, junkyard ECU | Key/firmware extraction | Debug locked or authenticated, keys only in HSM, **flash encryption**, secure boot, unique per-device keys |
| T8 | Diagnostic abuse | OBD/DoIP tester, malicious dongle | Reprogramming, feature unlock | UDS **0x29** certificate authentication, roles, session timeouts, OBD traffic filtered at gateway |
| T9 | Privacy leak | Apps, logs, phonebook, location | GDPR / DPDP Act | Data minimisation, encrypted user data (FBE), per-profile separation, consent |
| T10 | Supply-chain malware in a third-party library | Build pipeline | Hidden backdoor | SBOM, signed builds, reproducible builds, SCA scanning, vendor CSMS clauses |

## 3.3 Security measures layer by layer

### Hardware and boot

| Measure | Detail |
|---|---|
| **Secure boot chain** | SoC boot ROM verifies the first bootloader with a key hash in **fuses**, each stage verifies the next: bootloaders → hypervisor IFS → QNX host → Android (**AVB**). MCU HSM verifies the MCU application. See the [secure boot flow](../06_Cryptography/docs/08-flow-diagrams.md#secure-boot-chain) |
| **Anti-rollback** | Version counters in fuses / RPMB / AVB rollback index |
| **HSM / TEE** | Keys for TLS, SecOC, V2X and OTA never leave the HSM or TrustZone; per-vehicle unique keys |
| **Debug lockdown** | JTAG/SWD disabled or certificate-unlocked; UART console off in production |
| **Memory protection** | **SMMU/IOMMU** so GPU, DMA and PCIe devices of one VM can't read another VM's memory; RPMB for counters; encrypted storage |
| **Secure storage** | Android file-based encryption, QNX encrypted file systems or dm-crypt; keys bound to hardware |

### Hypervisor and QNX host

| Measure | Detail |
|---|---|
| **Spatial isolation** | Stage-2 page tables: each VM sees only its own RAM; SMMU applies the same to devices |
| **Temporal isolation** | Fixed CPU budgets / priorities so the cluster always gets CPU time; GPU scheduling priority for the cluster |
| **Minimal shared devices** | Only needed virtio devices; pass-through only where safe |
| **QNX security policy** | **secpol** types and **abilities** (least privilege for every process), **pathtrust** (only trusted paths can execute), signed binaries, no root daemons. See [QNX security commands](../05_Operating-System/QNX/QNX-Commands.md) |
| **Vehicle API allow-list** | Vehicle server exposes only approved properties to Android; rate limits; writes checked against vehicle state |

### Android guest

| Measure | Detail |
|---|---|
| **Verified boot (AVB)** + dm-verity | System partitions read-only and verified |
| **SELinux enforcing** | Mandatory access control for every process; CTS/VTS tests |
| **App sandbox + permissions** | Car-specific permissions (e.g. `CAR_SPEED`, `CONTROL_CAR_CLIMATE`) granted only to privileged apps |
| **Monthly security patches** | Android Security Bulletin; OEM must ship them OTA |
| **Restricted ports** | ADB off in production, USB in charge/media mode only, developer options locked |
| **Driver distraction rules** | UX restrictions while driving (also a safety requirement) |

### MCU, network and vehicle side

| Measure | Detail |
|---|---|
| **SecOC** | AES-CMAC + freshness on safety/security-relevant CAN/Ethernet PDUs ([flow](../06_Cryptography/docs/08-flow-diagrams.md#autosar-secoc)) |
| **Plausibility checks** | MCU rejects commands that make no sense for the vehicle state (e.g. "open trunk" at 100 km/h) |
| **SoC ↔ MCU link** | CMAC + counter on SPI frames with a per-boot session key, MACsec on Ethernet, hardware isolation for on-chip IPC: see [Architecture 1.6](01-Architecture.md#16-protecting-the-soc--mcu-link-spi-ethernet-ipc-gpio) |
| **Firewall / gateway** | Ethernet switch ACLs, VLANs, stateful filtering between IVI and vehicle domains |
| **MACsec / IPsec / TLS** | Encrypt and authenticate Ethernet links (MACsec at layer 2 is popular for zonal links) |
| **IDS / IDPS** | AUTOSAR **IdsM** on ECUs + host IDS on the SoC; events to the OEM **VSOC** (vehicle security operations centre) |
| **Diagnostics** | UDS 0x29 authentication, role-based access, logging |

### Process

| Measure | Detail |
|---|---|
| **TARA** per ISO/SAE 21434 for the unit and each feature | Basis for cybersecurity goals and requirements |
| **Secure development** | [Secure coding guidelines](../10_Coding-Rules/Secure-Coding-Guidelines.md), static analysis, fuzzing virtio/vsock/BT/media parsers, penetration tests |
| **SBOM + vulnerability monitoring** | Track Android, Linux, QNX, open-source CVEs; patch within defined SLAs |
| **Incident response** | VSOC monitoring, OTA fixes, coordinated disclosure / bug bounty |

## 3.4 Quick checks on a real or lab system

| Check | Command / method | Expect |
|---|---|---|
| Android SELinux mode | `adb shell getenforce` | `Enforcing` |
| Android verified boot state | `adb shell getprop ro.boot.verifiedbootstate` | `green` (locked, OEM key) |
| ADB disabled in production | USB connect, `adb devices` | No device |
| QNX processes running as root | `pidin users` (see [QNX commands](../05_Operating-System/QNX/QNX-Commands.md), rows 71–90) | Drivers and services run under their own user IDs; few stay root |
| QNX security policy active | `ls -l /proc/boot/secpol.bin`, `secpol -v` | Policy present and loaded before drivers start |
| Open network ports on IVI | `nmap` from the lab subnet only | Only documented services |
| CAN reachability from IVI | Try to send a frame from the Android VM | Impossible: no CAN device in the VM |

> ⚠ Run active tests (nmap, fuzzing, CAN injection) **only on your own lab hardware or isolated lab networks**, never on a car on the road or a vehicle you don't own.

## References

- UN R155 (CSMS) incl. Annex 5 threat list: https://unece.org/transport/documents/2021/03/standards/un-regulation-no-155-cyber-security-and-cyber-security
- Android Automotive security: https://source.android.com/docs/automotive/start/security · Android security bulletins: https://source.android.com/docs/security/bulletin
- QNX Hypervisor (ASIL D, virtio, Android guests): https://qnx.software/en/software/products-and-solutions/qnx-hypervisor-and-hypervisor-for-safety
- AUTOSAR SecOC and IdsM specifications: https://www.autosar.org/standards
- Miller & Valasek, "Remote Exploitation of an Unaltered Passenger Vehicle" (2015), the Jeep case study
