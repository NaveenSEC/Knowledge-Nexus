# 1. IVI unit architecture: QNX host, Android on top, AUTOSAR on the MCU

[← Automotive IVI Unit](README.md)

> [!WARNING]
> **Heads-up: how this content was made.** Gathered from **publicly available documents** (QNX Hypervisor product briefs and documentation, Qualcomm Snapdragon Ride Flex material, AUTOSAR public specifications) **with the help of Claude**. The layout below is a **typical reference design**, not any specific OEM's product.

## 1.1 Hardware blocks

```mermaid
flowchart TB
    subgraph BOX["IVI unit (one housing, one PCB or two)"]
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

### 1.1.1 Automotive Ethernet backbone: to TCU, zonal controllers and ADAS sensors

```mermaid
flowchart LR
    subgraph IVI["IVI unit"]
        direction TB
        MAC["SoC Ethernet MACs<br/>(RGMII / SGMII / USXGMII)"] --> SWI["Automotive Ethernet switch<br/>TSN, VLAN, ACL, MACsec,<br/>gPTP time master"]
        MCUE["Safety MCU MAC"] --> SWI
        SWI --> PHY1["PHY 1000BASE-T1"]
        SWI --> PHY2["PHY 100BASE-T1"]
        SWI --> PHY3["PHY 2.5/5/10GBASE-T1<br/>(multi-gig)"]
        SWI --> PHY4["PHY 10BASE-T1S<br/>(multidrop)"]
    end
    PHY1 -- "1 pair UTP, H-MTD / MATEnet connector" --> TCU
    PHY2 --> ZON
    PHY3 --> ADAS
    PHY4 --> SMALL["Small nodes on one shared pair<br/>(lights, sensors, actuators)"]
    subgraph TCU["TCU (telematics)"]
        direction TB
        T1["4G/5G modem + SIM/eSIM"] --- T2["App processor + HSM"]
        T2 --- T3["GNSS, eCall, V2X radio"]
    end
    subgraph ZON["Zonal controller (×2–4)"]
        direction TB
        Z1["Ethernet PHY/switch"] --- Z2["MCU with HSM<br/>(AUTOSAR Classic)"]
        Z2 --- Z3["CAN-FD / LIN transceivers"]
        Z2 --- Z4["Smart fuses (eFuse), high-side drivers"]
    end
    subgraph ADAS["ADAS sensors / controller"]
        direction TB
        A1["Lidar (Ethernet)"]
        A2["Imaging radar (Ethernet)"]
        A3["ADAS domain controller<br/>(if not inside the IVI unit)"]
    end
```

| Block | Typical parts (public examples) | Job |
|---|---|---|
| **Ethernet switch** | NXP SJA1110, Marvell 88Q5xxx/88Q6xxx, Broadcom BCM8956x, Microchip LAN937x | Forward frames between ports, **VLANs**, ACLs, TSN scheduling, **MACsec** on supported ports, port mirroring for IDS |
| **PHYs** | 100BASE-T1, 1000BASE-T1 (one twisted pair), 2.5/5/10GBASE-T1 multi-gig for cameras/lidar, **10BASE-T1S** multidrop replacing CAN on small nodes | Electrical link over unshielded single-pair cable |
| **Time sync** | gPTP (IEEE 802.1AS) | Common clock for sensor fusion and logging |
| **TCU** | 5G modem, eSIM, GNSS, eCall, V2X, own HSM | Only cellular link to the cloud |
| **Zonal controller** | MCU with Ethernet + CAN-FD/LIN + eFuses | Powers and controls everything in its zone; converts Ethernet ↔ CAN/LIN |

**Security of this block**

| Threat | Protection |
|---|---|
| Compromised TCU sends frames to the vehicle | **VLAN separation**, switch **ACLs** (allow only listed MAC/IP/ports from the TCU), firewall in the IVI unit, rate limits |
| Sniffing or injecting on a cable (physical tap) | **MACsec** (IEEE 802.1AE, GCM-AES) with MKA keys from the HSM on links that cross the cabin |
| Spoofed SOME/IP services or service discovery | SOME/IP-SD restrictions, **SecOC** or TLS on critical services, IAM in AUTOSAR Adaptive |
| Fake time (gPTP) to confuse sensor fusion | Restrict grandmaster ports, monitor offsets; authenticated PTP where supported |
| Switch reconfigured by malware | Switch firmware **secure boot**, configuration locked after startup, management interface only from the safety MCU |
| Unused port used as entry | Disable unused ports and PHYs; IDS on mirrored traffic |

### 1.1.2 Displays: cluster, centre display, HUD, passenger display

```mermaid
flowchart LR
    subgraph IVI["IVI unit"]
        direction TB
        GPUD["GPU + display processor (DPU)<br/>composes layers per display"] --> OUTS["Video outputs<br/>MIPI DSI / eDP / DP"]
        OUTS --> SER["SerDes serializers<br/>(FPD-Link / GMSL / ASA Motion Link / MIPI A-PHY)"]
        SAFE["Safety monitor<br/>(CRC of telltale area,<br/>frozen-frame check)"] -.-> GPUD
    end
    SER -- "coax or STP, Gbit/s video +<br/>back-channel (I²C, GPIO, touch)" --> DES1
    SER --> DES2
    SER --> DES3
    SER --> DES4
    subgraph CL["Instrument cluster display"]
        DES1["Deserializer"] --> TC1["Timing controller (TCON)"] --> P1["LCD / OLED panel + backlight"]
    end
    subgraph CD["Centre display"]
        DES2["Deserializer"] --> TC2["TCON"] --> P2["Panel"]
        TOUCH["Touch controller"] -- "touch data over back-channel" --> DES2
    end
    subgraph HUD["Head-up display"]
        DES3["Deserializer"] --> PGU["Picture generation unit<br/>(TFT / DLP / laser) + mirrors"]
    end
    subgraph PD["Passenger / rear display"]
        DES4["Deserializer"] --> TC4["TCON"] --> P4["Panel"]
    end
```

| Block | Typical parts (public examples) | Job |
|---|---|---|
| **GPU + DPU** in the SoC | Part of the SoC | Renders cluster (QNX host) and IVI (Android) layers; hypervisor gives the cluster priority |
| **SerDes** | TI **FPD-Link** III/IV, ADI **GMSL2/GMSL3**, open standards **ASA Motion Link** and **MIPI A-PHY** | Carries uncompressed video several metres over one coax, plus a low-speed back-channel |
| **Display module** | Deserializer, TCON, panel, backlight driver, small MCU, touch controller | Shows the image, returns touch and diagnostics |
| **HUD** | Picture generation unit, mirrors, sometimes AR warping in the SoC | Projects speed and ADAS info into the windscreen |

**Security and safety of this block**

| Threat | Protection |
|---|---|
| Wrong or frozen speed / missing warning on the cluster | **Safety monitor**: CRC over telltale and speed regions, frozen-frame and timeout detection (in the DPU, SerDes or display), fallback telltales; this is mainly an **ISO 26262** requirement |
| Video injected on the SerDes cable (fake image) | Link-layer **authentication/encryption** where the SerDes supports it (newer ASA Motion Link and MIPI A-PHY security options; HDCP on some links for content protection); otherwise detect via the safety CRC |
| Back-channel abuse (I²C/GPIO tunnelled to the display module) | Allow-list of I²C addresses and registers in the serializer, no flashing of display firmware over the back-channel without authentication |
| Malicious display/touch firmware | **Secure boot** and signed updates for the display MCU; validate touch coordinates and rates in the SoC |
| Android drawing over the cluster area | Hypervisor/DPU assigns the **cluster layer to the QNX host only**; Android has no access to that display pipeline |
| Distraction | UX restrictions while driving on the centre/passenger displays |

### 1.1.3 Cameras and radar: ADAS, surround view, driver monitoring (DMS)

```mermaid
flowchart LR
    subgraph CAMS["Cameras (front, surround, rear, cabin)"]
        direction TB
        IS["Image sensor<br/>(e.g. 8 MP front, 3 MP surround)"] --> CSER["Serializer<br/>(+ power over coax)"]
        IRL["IR LEDs (DMS / OMS)"] -.-> IS
    end
    subgraph IVI["IVI unit"]
        direction TB
        QDES["Quad deserializer hub"] --> CSI["MIPI CSI-2 into SoC"]
        CSI --> ISP["ISP (debayer, HDR, tone mapping)"]
        ISP --> NPU["NPU / DSP perception<br/>(lanes, objects, driver gaze)"]
        ISP --> SV["Surround view / rear camera<br/>(QNX host, early boot)"]
        NPU --> FUS["Sensor fusion + planning"]
        ETHIN["Ethernet / CAN-FD input"] --> FUS
    end
    CSER -- "coax: video down,<br/>control + power up" --> QDES
    subgraph RAD["Radars (front + 4 corners)"]
        direction TB
        MMIC["77 GHz radar MMIC / transceiver"] --> RPROC["Radar processor<br/>(FFT, detection, tracking)"]
    end
    RPROC -- "object list over CAN-FD,<br/>or raw data over Ethernet" --> ETHIN
    subgraph OTH["Other sensors"]
        LID["Lidar (Ethernet)"]
        USS["Ultrasonic park sensors<br/>(via park ECU / LIN / DSI3)"]
    end
    LID --> ETHIN
    USS --> ETHIN
```

| Block | Typical parts (public examples) | Job |
|---|---|---|
| **Camera module** | Image sensor (Sony, onsemi, OmniVision), lens, serializer, power-over-coax | Front ADAS camera, 4 surround-view cameras, rear camera, cabin **DMS/OMS** IR camera |
| **Deserializer hub** | Quad GMSL/FPD-Link deserializers | Brings up to 4 cameras into one MIPI CSI-2 port; sends control (I²C) back to the cameras |
| **ISP + NPU** | In the SoC | Image processing, neural-network perception |
| **Radar** | 77 GHz MMIC (TI, NXP, Infineon) + radar processor | Distance and speed of objects; works in rain and darkness |
| **Lidar, ultrasonic** | Ethernet lidar; ultrasonic via park ECU | 3D shape; close-range parking |

**Security of this block**

| Threat | Protection |
|---|---|
| Fake or replayed camera video on the coax (man in the middle) | **Camera stream authentication**: MIPI's automotive security framework (camera service extensions with end-to-end integrity) or SerDes link security where supported; frame counters + timestamps; cross-check with radar/lidar in fusion |
| Camera control abuse over the back-channel (change exposure, reflash sensor) | Restrict I²C commands in the deserializer/serializer, authenticated control (MIPI CCISE-style), signed camera firmware |
| Radar messages spoofed on CAN-FD | **SecOC** on radar object lists; plausibility against camera |
| Physical attacks on perception (adversarial patches, radar jamming, laser on lidar) | Not solvable by crypto: **sensor fusion**, redundancy, plausibility, degrade gracefully and warn the driver |
| Privacy: cabin camera (DMS) images leaving the car | Process on-device, don't store or upload images, encrypt any stored data, clear user consent |
| Rear camera must work even if Android is compromised | Rear/surround view runs in the **QNX host**, starts before Android ([boot sequence](#14-boot-sequence-why-the-cluster-comes-up-before-android)) |

### 1.1.4 CAN-FD / LIN side (for completeness)

```mermaid
flowchart LR
    MCU["Safety MCU<br/>(CAN-FD controllers + HSM)"] --> TR1["CAN-FD / CAN SIC transceiver"] -- "twisted pair, 2–5 Mbit/s" --> B1["Body / chassis / powertrain ECUs"]
    MCU --> TR2["LIN transceiver"] -- "single wire, 20 kbit/s" --> B2["Switches, sensors, motors"]
    MCU --> TR3["CAN XL transceiver (newer)"] -- "up to ~20 Mbit/s" --> B3["Zonal / high-rate nodes"]
```

| Threat | Protection |
|---|---|
| Frame injection or replay on CAN | **SecOC** (AES-CMAC + freshness), IDS (IdsM) on the MCU, gateway filtering |
| Eavesdropping on CAN XL | **CANsec** (link-layer authentication/encryption for CAN XL) |
| LIN abuse | LIN has no security: keep LIN nodes non-critical, validate in the master |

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
| SoC ↔ safety MCU | SPI, Ethernet or mailbox | Message authentication (SecOC-like) or a protected link; MCU validates every command (plausibility, vehicle state). Details: [1.6](#16-protecting-the-soc--mcu-link-spi-ethernet-ipc-gpio) |
| MCU ↔ other ECUs | CAN-FD / LIN | **SecOC** (AES-CMAC + freshness) on safety- and security-relevant PDUs |
| SoC ↔ TCU / zonal ECUs / ADAS sensors | Automotive Ethernet, SOME/IP, DDS | VLANs, switch ACLs, **MACsec** or IPsec/TLS, firewall |
| SoC ↔ displays, cameras | SerDes (GMSL, FPD-Link) | HDCP/link protection where available; cluster frame **CRC checks** for safety |
| Unit ↔ cloud | Through TCU (4G/5G) | Mutual TLS 1.3 with device certificates in HSM |

## 1.6 Protecting the SoC ↔ MCU link (SPI, Ethernet, IPC, GPIO)

The arrow "SPI / Ethernet / IPC: signals, power commands, heartbeat" is a **security boundary**: the SoC runs Android and a large software stack, while the MCU switches power and talks to the vehicle buses. If an attacker can **inject, change or replay** messages on this link, they can fake vehicle signals for the cluster, send power commands, or hide a dead SoC from the watchdog.

**Short answer: yes, SPI data can be protected with cryptography.** SPI itself has no security, so the protection is added **on top of it, at the message level**, the same way SecOC protects CAN. Ethernet has its own standard (MACsec). On-chip IPC and GPIO lines are protected mainly by **hardware isolation and plausibility checks**, not crypto.

### Overview

| Link | Built-in security | Crypto you can add | Other protection | Typical choice |
|---|---|---|---|---|
| **SPI** (or UART, I²C) between SoC and MCU | None: plain bits on PCB traces | **Message MAC** (AES-CMAC, SecOC-style) + freshness counter; optionally **AEAD** (AES-GCM / AES-CCM) if the data must also be secret | Short buried traces, no test points, tamper-evident housing, CRC/E2E for safety | CMAC + counter with a **session key per boot** |
| **Ethernet** (100BASE-T1 / 1000BASE-T1, or RGMII on the board) | None at layer 2 | **MACsec** (IEEE 802.1AE, GCM-AES) with **MKA** key agreement; or **IPsec**, **TLS/DTLS**; or **SecOC over SOME/IP** | VLANs, switch ACLs, rate limits | MACsec in switch/PHY hardware; SecOC for selected signals |
| **On-chip IPC** (mailbox, shared memory between cores or VMs on the same SoC) | Hardware access control if configured | Usually **not useful**: both sides share the same chip and key storage | **SMMU / MPU / bus firewalls** (TrustZone address-space controllers, resource domain controllers), hypervisor stage-2 tables, message validation | Hardware isolation + strict message parsing |
| **GPIO lines** (wake, reset, interrupt, power-good) | None | **Not possible**: a single wire carries no data to sign | MCU owns reset; SoC can only *request*; debounce, timing windows, plausibility | Design so a stuck/forced line fails safe |

### SPI: secure message format

```text
| Header (ID, length) | Counter (4 B) | Payload (n B) | MAC (8–16 B, truncated AES-CMAC) | CRC (E2E, optional) |
          └──────────── covered by the MAC ─────────────┘
```

- **Integrity + authenticity:** `MAC = AES-CMAC(K_session, ID ‖ counter ‖ payload)`, truncated to 64–128 bits. A forged or modified frame is rejected.
- **Freshness (anti-replay):** a **monotonic counter per direction**. The receiver accepts only `counter > last_accepted` (allow a small window if frames can be lost).
- **Confidentiality (optional):** use **AES-GCM** or **AES-CCM** instead of CMAC if the payload is secret (e.g. key material during provisioning, user data). Vehicle signals and power commands usually need **authenticity, not secrecy**.
- **Safety vs security:** keep the AUTOSAR **E2E** CRC/alive counter for random errors (ISO 26262); the CMAC protects against **deliberate** attacks. They complement each other.
- **AUTOSAR:** SecOC works on PDUs and doesn't care about the bus, so the same SecOC module can protect PDUs sent over an SPI-based IPC driver. See the [SecOC flow](../06_Cryptography/docs/08-flow-diagrams.md#autosar-secoc).

### SPI: key setup at every boot

```mermaid
sequenceDiagram
    participant SOC as SoC (key in TEE / HSM, not in Android)
    participant MCU as Safety MCU (key in HSM / SHE slot)
    Note over SOC,MCU: End of line: same long-term key K_link injected into both HSMs<br/>(or each side gets a certificate for an ECDH handshake)
    MCU->>SOC: Nonce N_mcu (from TRNG)
    SOC->>MCU: Nonce N_soc + CMAC(K_link, N_mcu ‖ N_soc)
    MCU->>MCU: Verify → SoC proved it holds K_link
    SOC->>SOC: K_session = KDF(K_link, N_mcu ‖ N_soc)
    MCU->>MCU: K_session = KDF(K_link, N_mcu ‖ N_soc)
    Note over SOC,MCU: Counters restart at 0 with a NEW key each boot,<br/>so old recorded frames never verify again
    SOC->>MCU: Frame: ID ‖ ctr ‖ payload ‖ CMAC(K_session, …)
    MCU->>MCU: Check MAC + counter, then plausibility of the command
```

Why a **session key per boot**: the counter can start from zero after every reset without persisting it in flash, and a frame recorded yesterday can't be replayed today. This is the same idea as SHE's KDF and TLS session keys ([HKDF / CMAC flows](../06_Cryptography/docs/08-flow-diagrams.md#hkdf)).

### Performance

| Item | Rough number | Comment |
|---|---|---|
| SPI clock | 10–50 MHz | 64-byte payload + 12 bytes overhead takes a few µs to send |
| AES-CMAC on an MCU HSM | a few µs for 64 bytes | Hardware AES; software AES on a small core is ~10× slower |
| Overhead per frame | Counter 4 B + MAC 8–16 B | Batch several signals in one frame to amortise it |
| Heartbeat at 10–100 Hz | negligible | Still authenticate it, otherwise a fake heartbeat can hide a dead SoC |

### Ethernet between SoC and MCU or switch

| Option | Layer | Protects | Notes |
|---|---|---|---|
| **MACsec** (802.1AE) + **MKA** (802.1X-2020) | 2 | Integrity, optional encryption (GCM-AES-128/256), replay (packet number) | Line-rate in switch/PHY hardware; protects everything on the link, including SOME/IP, PTP and diagnostics |
| **IPsec** | 3 | Integrity + encryption per IP flow | More CPU cost; flexible routing |
| **TLS 1.3 / DTLS 1.3** | 4–7 | Per connection, mutual certificate authentication | Good for SoC ↔ TCU / backend, heavy for small MCUs |
| **SecOC over SOME/IP** | PDU | Selected signals end-to-end, even across gateways | Same CMAC + freshness as CAN |

### What crypto can't fix

| Situation | Why crypto doesn't help | What does |
|---|---|---|
| The SoC host itself is compromised | It holds a valid key and sends correctly MAC'd but **malicious** commands | Keep the key in the **TEE / QNX host, never in Android**; MCU **plausibility checks** (no "power off ADAS" at speed); rate limits; the MCU stays the final authority for safety actions |
| Attacker probes the PCB and reads the key from flash | Key was stored in normal memory | Keys only in **HSM / SHE slots / TEE**, never on the SPI bus, never in plain flash |
| GPIO reset/wake line forced by a probe | A wire can't carry a MAC | Fail-safe design: MCU owns resets, SoC only *requests*; detect abnormal toggling |
| Same-chip IPC between VMs | Both ends share hardware; a key wouldn't separate them | **SMMU, stage-2 page tables, mailbox access control**, strict message parsing |

### Try it: STM32 + Raspberry Pi over SPI

| Step | What to do |
|---|---|
| 1 | Pi 4 as "SoC" (SPI master), STM32 B-U585I-IOT02A as "safety MCU" (SPI slave): [home-lab wiring](../01_Home-Lab/Connections.md) |
| 2 | Put the same 128-bit test key on both (lab only; on the STM32 later in the secure world) |
| 3 | Pi sends `ID ‖ counter ‖ payload ‖ CMAC` (Python `cryptography` library); STM32 checks it with its AES peripheral |
| 4 | Attack it: change one payload byte, replay an old frame, send a counter that goes backwards: all must be rejected and logged |
| 5 | Add the nonce + KDF handshake from the diagram above so the key changes at every boot |

Related code: [CMAC / SecOC lab](../06_Cryptography/labs/04_cmac_secoc.py), [STM32 TrustZone and crypto exercises](../01_Home-Lab/07-STM32-Discovery.md).

## References

- QNX Hypervisor 8.0 / for Safety 8.0 product pages and briefs: https://qnx.software/en/software/products-and-solutions/qnx-hypervisor-and-hypervisor-for-safety
- QNX Advanced Virtualization Frameworks overview (Android guest, cluster in host): https://www.qnx.com/developers/docs/7.1/com.qnx.doc.qavf.overview/topic/overview.html
- Qualcomm Snapdragon Ride (Ride Flex mixed criticality): https://www.qualcomm.com/automotive/solutions/snapdragon-ride
- AUTOSAR Classic and Adaptive Platform specifications: https://www.autosar.org/standards
- Android Automotive OS: https://source.android.com/docs/automotive
