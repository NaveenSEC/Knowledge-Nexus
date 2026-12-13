# 1. Convergent unit architecture: QNX host, Android on top, AUTOSAR on the MCU

[← Automotive Convergent Unit](README.md)

> [!WARNING]
> **Heads-up: how this content was made.** Gathered from **publicly available documents** (QNX Hypervisor product briefs and documentation, Qualcomm Snapdragon Ride Flex material, AUTOSAR public specifications) **with the help of Claude**. The layout below is a **typical reference design**, not any specific OEM's product.

## 1.1 Hardware blocks

```mermaid
flowchart TB
    subgraph BOX["Convergent unit (one housing, one PCB or two)"]
        direction TB
        subgraph SOC["High-performance SoC (Arm Cortex-A + GPU + NPU + DSP)"]
            direction LR
            CPU["CPU clusters<br/>(A-class, 8–16 cores)"]
            GPU["GPU<br/>(cluster + IVI + HUD rendering)"]
            NPU["NPU / DSP<br/>(ADAS perception, voice)"]
            SIL["Safety island<br/>(R-/M-class cores, lockstep)"]
            TEE["TrustZone TEE + crypto engine<br/>+ secure boot ROM + fuses"]
        end
        MCU["Safety / vehicle MCU<br/>(AURIX / RH850 / S32K)<br/>AUTOSAR Classic + HSM"]
        PMIC["PMIC + power supervision"]
        SW["Ethernet switch<br/>(100/1000BASE-T1, TSN)"]
        SER["SerDes (GMSL / FPD-Link)<br/>to displays and cameras"]
        MEM["LPDDR5 + UFS / eMMC<br/>(A/B partitions, RPMB)"]
        AUD["Audio DSP / amplifier link"]
        SOC <--> MCU
        SOC <--> SW
        SOC <--> SER
        SOC <--> MEM
        PMIC --> SOC
        PMIC --> MCU
    end
    CAN["CAN-FD / LIN buses<br/>to body, chassis, powertrain"] <--> MCU
    ETH["Automotive Ethernet backbone<br/>to TCU, zonal controllers, ADAS sensors"] <--> SW
    DISP["Cluster, centre display, HUD,<br/>passenger display"] <--> SER
    CAM["Cameras, radar (ADAS / surround view / DMS)"] <--> SER
```

| Block | Job | Why it is separate |
|---|---|---|
| **SoC** | Runs the hypervisor, cluster, IVI, ADAS perception | Needs GHz cores, GPU, NPU and gigabytes of RAM |
| **Safety island** (on SoC) | Monitors the big cores, safe state for display/ADAS | Lockstep R/M cores reach ASIL-D where A-cores can't |
| **Safety MCU** | Wakes the SoC, talks to CAN/LIN, power modes, network management, watchdog of the SoC, SecOC | Boots in milliseconds, stays alive in sleep, certified AUTOSAR stack, own HSM |
| **HSM** (in MCU and SoC) | Keys, secure boot verification, CMAC/AES/ECC, TRNG | Keys never leave hardware |
| **Ethernet switch** | Connects SoC to TCU, zonal ECUs, sensors; VLANs and filtering | First network firewall point |
| **SerDes** | Carries video to displays and from cameras over coax | Gbit/s video can't go over Ethernet cheaply |

Example of a mixed-criticality SoC in production: Qualcomm's **Snapdragon Ride Flex** lets cockpit and automated-driving functions share one chip, and Qualcomm says it is commercialised for cockpit + ADAS integration. Its partners claim **25–50 % cost saving** compared with two separate SoCs. BYD's 2026 Xuanji 2.0 central platform goes further and also merges electric-propulsion control (see [OEM comparison](05-OEM-Comparison.md)).

## 1.2 Software stack: QNX host with Android on top

```mermaid
flowchart TB
    HW["SoC hardware: CPU cores, GPU, NPU, SMMU/IOMMU, TrustZone"]
    subgraph TZ["Secure world (TrustZone, EL3/S-EL1)"]
        TA["Trusted OS + trusted apps<br/>(keys, DRM, attestation)"]
    end
    subgraph HYP["QNX Hypervisor for Safety (EL2) on QNX OS for Safety: ASIL-D certified"]
        direction LR
        subgraph HOST["QNX host / safety VM (ASIL-B/D)"]
            CL["Instrument cluster<br/>+ telltales (safe rendering)"]
            RVC["Rear-view camera<br/>(early, < 2 s)"]
            VS["Vehicle server<br/>(signals from MCU)"]
            ADS["ADAS partition<br/>(perception / planning; may be own VM)"]
            DM["Device managers:<br/>GPU, display, audio, storage"]
        end
        subgraph AND["Android Automotive guest VM (QM)"]
            APPS["Apps: maps, media, voice,<br/>Play Store (if GAS)"]
            CS["Car Service + Vehicle HAL"]
            AK["Android kernel + virtio drivers"]
        end
        subgraph LNX["Optional Linux guest (QM)"]
            TEL["Telematics client, OTA agent,<br/>data logger, containers"]
        end
    end
    HW --> TZ
    HW --> HYP
    CS <-- "virtio-vsock: vehicle properties" --> VS
    AK <-- "virtio-gpu / blk / net / snd / input" --> DM
```

**What "Android running on top of QNX" really means:**

| Layer | Runs | Criticality | Why there |
|---|---|---|---|
| **QNX Hypervisor (host)** | Microkernel-based type-1 hypervisor; the QNX Hypervisor for Safety variant is certified to ISO 26262 ASIL D | ASIL D | Small, certified, deterministic; owns the hardware |
| **QNX VM / host services** | Cluster, telltales, rear camera, chimes, device drivers | ASIL B | Must start fast and must keep working if Android crashes or is hacked |
| **Android Automotive guest** | Infotainment UI, apps, maps, media, voice | QM (no safety rating) | Huge app ecosystem, frequent updates, large attack surface |
| **Linux guest (optional)** | OTA agent, logging, containers, AI services | QM | Open-source tooling |

QNX's own reference design puts the instrument cluster in the QNX host and draws it on the dashboard display, while the infotainment apps run in an **Android guest**. Other infotainment functions stay in the QNX host but are drawn on the head unit next to the apps. Android sees **virtual devices** (virtio-gpu, virtio-net, virtio-snd, virtio-input, virtio-blk). Vehicle data (speed, gear, HVAC) reaches Android's **Vehicle HAL** through a **QNX vehicle server** over **virtio-vsock**, never by Android talking to CAN directly.

> 💡 Alternatives you will meet: **Linux + KVM/Xen** host, **Green Hills INTEGRITY Multivisor**, **OpenSynergy COQOS**, **Android with pKVM**, or two separate SoCs (cheaper to certify, more expensive to build). Some OEMs (e.g. Tesla) skip the hypervisor and use **separate computers** for infotainment and autopilot.

## 1.3 AUTOSAR on the MCU (and on the SoC)

```mermaid
flowchart TB
    subgraph MCU["Safety MCU: AUTOSAR Classic (OSEK-based OS, static config)"]
        direction TB
        APP["SW-Cs: power state machine, SoC supervisor,<br/>gateway routing, diagnostics, vehicle signals"]
        RTE["RTE"]
        subgraph BSW["Basic software"]
            direction LR
            COM["COM / PduR /<br/>CanIf / LinIf / SoAd"]
            SEC["SecOC + Csm/CryIf<br/>→ HSM driver"]
            NM["CanNm / EcuM / BswM<br/>(sleep / wake)"]
            DIAG["Dcm / Dem<br/>(UDS, 0x27/0x29)"]
            WD["WdgM<br/>(SoC heartbeat)"]
            IDS["IdsM<br/>(security events)"]
        end
        APP --> RTE --> BSW
    end
    subgraph SOCA["SoC: AUTOSAR Adaptive (optional) on QNX or Linux"]
        direction TB
        EM["Execution Mgmt, State Mgmt"]
        CM["ara::com over SOME/IP or DDS"]
        UCM["UCM (Update & Config Mgmt) for OTA"]
        IAM["IAM, Crypto, Persistency, Log"]
    end
    MCU <-- "SPI / Ethernet / IPC:<br/>signals, power commands, heartbeat" --> SOCA
    CANB["CAN-FD / LIN"] <--> MCU
```

| Where | Stack | Typical jobs |
|---|---|---|
| **MCU** | **AUTOSAR Classic** (Vector MICROSAR, Elektrobit tresos, ETAS RTA, …) | CAN/LIN communication, **SecOC** on received/sent PDUs, network management (wake/sleep), **power sequencing of the SoC**, watchdog/heartbeat of the SoC, UDS diagnostics, security event logging (IdsM) |
| **SoC** | **AUTOSAR Adaptive** (optional; e.g. Mahindra's MAIA uses Vector MICROSAR Adaptive on its HPCs) or OEM middleware (SOME/IP, DDS, gRPC) | Service-oriented communication, **UCM** for OTA, state management, ara::crypto, IAM |

## 1.4 Boot sequence: why the cluster comes up before Android

```mermaid
sequenceDiagram
    participant MCU as Safety MCU (AUTOSAR)
    participant ROM as SoC boot ROM
    participant HYP as QNX Hypervisor
    participant QNX as QNX host (cluster, RVC)
    participant ANDR as Android guest
    MCU->>MCU: Wake on CAN / ignition, secure boot via HSM (~50 ms)
    MCU->>ROM: Release SoC reset, enable power rails
    ROM->>ROM: Verify signed bootloaders (fuse key hash)
    ROM->>HYP: Verified QNX IFS with hypervisor
    HYP->>QNX: Start host services
    QNX-->>MCU: Heartbeat starts
    Note over QNX: Rear-view camera on screen in ≤ 2 s (FMVSS 111 / UN R158 require it promptly)<br/>Cluster telltales visible in ~2–4 s
    HYP->>ANDR: Start Android VM (verified boot, AVB)
    Note over ANDR: Android home screen in ~10–20 s, apps later
    MCU->>MCU: If no heartbeat → reset SoC / safe state
```

## 1.5 How data moves

| Path | Transport | Protection |
|---|---|---|
| Android ↔ QNX vehicle server | virtio-vsock (shared memory) | Allow-list of vehicle properties; Android can **read** most, **write** only a few (HVAC, seat), never ADAS/brakes |
| SoC ↔ safety MCU | SPI, Ethernet or mailbox | Message authentication (SecOC-like) or a protected link; MCU validates every command (plausibility, vehicle state) |
| MCU ↔ other ECUs | CAN-FD / LIN | **SecOC** (AES-CMAC + freshness) on safety- and security-relevant PDUs |
| SoC ↔ TCU / zonal ECUs / ADAS sensors | Automotive Ethernet, SOME/IP, DDS | VLANs, switch ACLs, **MACsec** or IPsec/TLS, firewall |
| SoC ↔ displays, cameras | SerDes (GMSL, FPD-Link) | HDCP/link protection where available; cluster frame **CRC checks** for safety |
| Unit ↔ cloud | Through TCU (4G/5G) | Mutual TLS 1.3 with device certificates in HSM |

## References

- QNX Hypervisor 8.0 / for Safety 8.0 product pages and briefs: https://qnx.software/en/software/products-and-solutions/qnx-hypervisor-and-hypervisor-for-safety
- QNX Advanced Virtualization Frameworks overview (Android guest, cluster in host): https://www.qnx.com/developers/docs/7.1/com.qnx.doc.qavf.overview/topic/overview.html
- Qualcomm Snapdragon Ride (Ride Flex mixed criticality): https://www.qualcomm.com/automotive/solutions/snapdragon-ride
- AUTOSAR Classic and Adaptive Platform specifications: https://www.autosar.org/standards
- Android Automotive OS: https://source.android.com/docs/automotive
