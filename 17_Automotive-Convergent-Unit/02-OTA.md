# 2. OTA updates end to end

[← Automotive Convergent Unit](README.md)

> [!WARNING]
> **Heads-up: how this content was made.** Gathered from **publicly available documents** (UN R156, ISO 24089 overviews, the Uptane standard, AUTOSAR UCM, Android A/B update documentation, MoRTH draft rules) **with the help of Claude**. The flow is a generic reference design.

OTA (over-the-air) update = deliver signed software from the OEM backend to **every ECU that needs it**, install it safely, prove what is installed, and roll back if something fails. The convergent unit is usually the **update master** for itself *and* for other ECUs.

## 2.1 The big picture

```mermaid
flowchart LR
    subgraph CLOUD["OEM backend"]
        direction TB
        BUILD["CI build + signing<br/>(HSM in the backend)"] --> IMG["Image repository<br/>(Uptane: signed images + metadata)"]
        CAMP["Campaign manager<br/>(which VINs, which versions)"] --> DIR["Director repository<br/>(Uptane: per-vehicle instructions)"]
        INV["Vehicle inventory<br/>(installed versions, RXSWIN)"]
    end
    subgraph CAR["Vehicle"]
        direction TB
        TCU["TCU / modem<br/>(4G/5G, mutual TLS)"]
        UM["Update master<br/>(in the convergent unit):<br/>Uptane full verification"]
        SOC["Convergent unit SoC<br/>A/B slots"]
        MCU["Unit's own MCU<br/>dual-bank flash"]
        ECU["Other ECUs<br/>(zonal, ADAS, body, BMS…)"]
        TCU --> UM
        UM --> SOC
        UM --> MCU
        UM -- "UDS over DoIP / CAN" --> ECU
    end
    DIR -- "metadata" --> TCU
    IMG -- "images (delta)" --> TCU
    UM -- "install report" --> INV
```

## 2.2 Step by step

```mermaid
sequenceDiagram
    participant B as OEM backend
    participant T as TCU
    participant M as Update master (convergent unit)
    participant D as Driver / HMI
    participant E as Target ECU
    B->>T: Campaign available (Director metadata, signed)
    T->>M: Forward
    M->>M: Verify Uptane metadata: root, timestamp, snapshot, targets (both repos agree?)
    M->>B: Download image / delta over TLS (resume on interruption)
    M->>M: Verify hash + signature of every image
    M->>D: Ask consent, show release notes (UN R156: inform user)
    D-->>M: Accept, car parked, battery OK
    M->>M: Check preconditions (gear P, SoC battery > x %, no charging fault)
    M->>E: UDS 0x10 programming session, 0x27/0x29 authenticate
    M->>E: 0x31 erase, 0x34/0x36/0x37 transfer, 0x31 check signature
    E->>E: Secure boot verifies the new image before running it
    M->>M: Install own SoC update into inactive slot B, set "try B once"
    M->>M: Reboot into B, health checks pass → mark B good, else roll back to A
    M->>B: Report results, new versions, RXSWIN (signed)
```

## 2.3 How each part is updated

| Target | Mechanism | Rollback |
|---|---|---|
| **Android guest** | Android **A/B (seamless) updates**, `update_engine`, **Android Verified Boot (AVB)** with rollback index | Boot-control HAL falls back to the old slot if boot fails |
| **QNX host / hypervisor / cluster** | A/B partitions or A/B IFS images; signed with OEM key; anti-rollback counter in RPMB/fuses | Bootloader picks the last good slot |
| **Bootloaders / firmware of the SoC** | Vendor A/B bootloader partitions | Vendor fallback; ⚠ highest risk, update rarely |
| **Safety MCU** | **Dual-bank flash**: write the inactive bank while running, swap on reset; or bootloader + UDS | Swap back if the new bank fails self-test |
| **Other ECUs** | **UDS flashing** (ISO 14229) over DoIP (Ethernet) or CAN-FD, driven by the update master; or **AUTOSAR Adaptive UCM** | Depends on ECU: A/B flash or "stay in bootloader until good image" |
| **Configuration / maps / ML models** | Signed data packages | Version + signature check |

**Delta updates** (only the changed bytes, e.g. bsdiff-style) save cellular data; the reconstructed image is verified against the **full image hash** before installing.

## 2.4 Security measures for OTA

| Threat | Measure |
|---|---|
| Fake or modified update | Images and metadata **signed** in the backend HSM; vehicle verifies with keys in its HSM / secure storage. **Uptane** uses two repositories (image + director) and multiple roles, so stealing one key isn't enough |
| Replay of an old, vulnerable version (rollback) | Version numbers in signed metadata + **anti-rollback counters** (AVB rollback index, RPMB, OTP) |
| Freeze attack (vehicle never told about updates) | Uptane **timestamp** metadata expires quickly; vehicle notices stale metadata |
| Man-in-the-middle | Mutual **TLS 1.3** with device certificates; but security does **not depend only on TLS** (signatures are end-to-end) |
| Mix-and-match of ECU versions | Director lists the exact set; vehicle checks dependencies; **RXSWIN** recorded |
| Compromised update master pushes bad firmware to other ECUs | Each target ECU verifies the signature itself (**secure boot / secure flashing**) and requires UDS **0x29** certificate authentication |
| Interrupted update bricks the car | A/B slots, dual-bank flash, power and parking preconditions, resume |
| Update while driving | Install only in safe state (parked, P), unless the change is approved as safe to install while driving |
| Leaked signing key | Keys in backend **HSM**, offline root key, key rotation through Uptane root metadata, separate keys per ECU family |
| Decrypting firmware to find bugs | Optional **image encryption** (per ECU or per model key); not a replacement for signatures |

## 2.5 Regulations for software updates

| Regulation / standard | What it requires |
|---|---|
| **UN R156** (SUMS) | OEM must run a certified **Software Update Management System**: track versions, **RXSWIN** (software identification per type approval), protect update integrity, inform users, ensure safety during updates. Mandatory in the EU for new vehicles since July 2024 |
| **ISO 24089** | Engineering standard for software update processes (supports R156) |
| **UN R155** (CSMS) | Cybersecurity management; OTA is one of the attack surfaces in Annex 5 |
| **India AIS-190** (with AIS-189 for cybersecurity) | India's SUMS standard; MoRTH draft rules (June 2026) make it mandatory in phases: L3+ automated vehicles first (from Oct 2026), OTA-capable vehicles between April and October 2028, all vehicles with any software-update capability from Oct 2029 |
| **China GB 44496** | China's software-update standard (aligned with R156) |
| **Uptane** (Linux Foundation / IEEE-ISTO) | Open OTA security framework used by many OEMs and suppliers |

## 2.6 Try it in the home lab

| Exercise | Board |
|---|---|
| Build Android A/B images and trigger a slot switch (`bootctl`, `update_engine_client`) | [Raspberry Pi 4 Android](../05_Operating-System/Android/Build-Android-Image-Raspberry-Pi-4.md) |
| RAUC or SWUpdate A/B update with signed bundles on Buildroot/Yocto | Pi 4 ([ways to build Linux](../05_Operating-System/Linux/Ways-to-Build-Linux.md)) |
| Dual-bank flash swap + signature check before swap | [STM32 B-U585I-IOT02A](../01_Home-Lab/07-STM32-Discovery.md) |
| Write a tiny Uptane-like verifier: root key → targets metadata → image hash | Python, any PC |

## References

- UNECE R155 / R156: https://unece.org/transport/vehicle-regulations-wp29/standards/addenda-1958-agreement-regulations-141-160
- Uptane standard: https://uptane.org
- Android A/B updates: https://source.android.com/docs/core/ota/ab · Android Verified Boot: https://source.android.com/docs/security/features/verifiedboot
- AUTOSAR Adaptive Update and Configuration Management (UCM): https://www.autosar.org/standards/adaptive-platform
- India MoRTH draft rules 125-T/125-U (AIS-189/190), June 2026: reported by Autocar Professional, https://www.autocarpro.in/news/india-drafts-mandatory-cybersecurity-software-update-rules-for-connected-and-autonomous-vehicles-133260
