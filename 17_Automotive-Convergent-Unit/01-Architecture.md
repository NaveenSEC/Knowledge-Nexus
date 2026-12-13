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
