# 5. Five OEMs compared: Mercedes-Benz, BYD, Toyota, Tesla, Mahindra

[← Automotive Convergent Unit](README.md)

> [!WARNING]
> **Heads-up: how this content was made.** Everything here comes from **public sources** (OEM press releases, supplier announcements, teardown and trade-press reports, checked 13 Dec 2026) and was compiled **with the help of Claude**. OEMs rarely publish exact ECU counts or internal security designs. Where a value is **not published**, the page says so and gives the **typical** practice instead. ✅ = stated by the OEM or a partner, 📰 = press/teardown report, ⚙ = typical industry practice (not confirmed for that OEM).

| OEM (region) | Model / platform used here | Why chosen |
|---|---|---|
| **Mercedes-Benz** (Germany) | CLA (2025) on **MMA** platform with **MB.OS** | First car fully on Mercedes' own operating system |
| **BYD** (China) | **Xuanji architecture 2.0** + Xuanji A3 chip (2026) | World's largest EV maker; central platform merging cockpit, ADAS and propulsion |
| **Toyota** (Japan) | RAV4 6th gen (2025/26) with **Arene** | Toyota's first step to software-defined vehicles; best-selling SUV |
| **Tesla** (US) | Model 3 / Model Y | Reference for zonal + central compute |
| **Mahindra** (India) | BE 6 / XEV 9e (2024) with **MAIA** | First Ethernet-based E/E architecture from an Indian OEM |

---

## 5.1 Summary table

| | Mercedes-Benz CLA | BYD (Xuanji 2.0) | Toyota RAV4 (Arene) | Tesla Model 3 / Y | Mahindra BE 6 / XEV 9e |
|---|---|---|---|---|---|
| **Architecture** | Central compute ("chip-to-cloud" MB.OS) ✅ | **Central computing platform** merging cockpit, ADAS and electric propulsion ✅ | **Domain** architecture: separate ADAS and cockpit computers 📰 | Central computer + **3 body/zone controllers** (front, left, right) 📰 | **Ethernet backbone, 3 HPCs + 3 zonal ECUs** ✅ (Vector) |
| **ECU count (public)** | CLA: not published. Older S-Class: **> 80 ECUs** ✅ | Not published | Not published | Not published as a number; Munro teardown: about **half** the ECUs of VW ID.4 / Ford Mach-E 📰 | 3 HPC + 3 zonal on the new backbone ✅; plus smaller ECUs (number not published) |
| **Cockpit / IVI compute** | NVIDIA-based central computing (press) 📰; MBUX on MB.OS | Xuanji A3 4 nm SoC (16-core CPU, 3-core NPU, ASIL-D certified) for the next platform ✅ | **Snapdragon Cockpit** platform ✅ | AMD Ryzen-based infotainment computer + separate FSD/Autopilot computer 📰 | **Snapdragon Cockpit** (SA8295, ~46 TOPS, press) + Snapdragon 5G modem ✅ |
| **Cluster + IVI + ADAS** | Separate computers per domain (MB.DRIVE ADAS) ⚙ | **One** central platform for all three ✅ | Cockpit and ADAS separate 📰 | IVI and Autopilot separate computers in one housing 📰 | Cockpit HPC + ADAS HPC + vehicle HPC ⚙ (3 HPCs ✅) |
| **OS on cockpit** | MB.OS (Mercedes' own; industry posts report Linux for IVI and QNX for cluster/safety, not confirmed by Mercedes) 📰 | DiLink (Android-based) ⚙/📰 | Toyota multimedia developed with Arene SDK ✅ | Linux-based Tesla OS 📰 | Android-based app platform (60+ apps) ✅/⚙; **MICROSAR Adaptive** on the HPCs ✅ |
| **How IVI connects to the car** | Through the central architecture; Ethernet backbone ⚙ | Inside the central platform; vehicle functions via the same computer ✅ | Cockpit domain ↔ gateway ↔ other domains ⚙ | IVI ↔ body controllers via the car computer and a gateway function 📰 | Over the **Ethernet backbone** to zonal ECUs ✅ |
| **OTA** | Regular OTA updates ✅ | OTA (DiLink, ADAS "God's Eye") 📰 | **Cockpit and ADAS** upgradable OTA; body and vehicle dynamics not 📰 | Whole-vehicle OTA since 2012 📰 | Real-time OTA ✅ |
| **Regulation** | UN R155 / R156 (EU mandatory since July 2024) | China **GB 44495** (cybersecurity) and **GB 44496** (software update) | UN R155/R156 (Japan applies them) | US: no type-approval rule; NHTSA best practices; R155/R156 for EU/other markets | India **AIS-189 / AIS-190** (draft rules, phased from Oct 2026); R155/R156 for exports |

---

## 5.2 Each OEM in short

### Mercedes-Benz: MB.OS on the CLA

- **Concept:** MB.OS is Mercedes' in-house **chip-to-cloud** operating system that separates hardware from software. The CLA is the first car on the **Mercedes Modular Architecture (MMA)** and the first to run fully on MB.OS ✅, with an **800 V** electrical system ✅.
- **Why:** Mercedes cites complexity: the previous S-Class has **more than 80 ECUs** ✅.
- **Infotainment:** MBUX on MB.OS, with Google-based maps embedded ✅; regular OTA updates ✅.
- **Security (public + typical):** EU type approval needs a certified **CSMS (R155)** and **SUMS (R156)**; a public vulnerability-disclosure process, as most OEMs run ⚙; HSM-backed secure boot and signed OTA ⚙.

```mermaid
flowchart LR
    CLOUD["Mercedes cloud / MB.OS backend"] --> TCU["Connectivity"]
    TCU --> CC["Central computing on MB.OS<br/>(infotainment, driver assistance,<br/>vehicle functions; exact split not published)"]
    CC --> ZONES["Vehicle ECUs and sensors"]
```

### BYD: Xuanji architecture 2.0

- **Concept:** BYD's central computing platform built around its own **4 nm Xuanji A3** chip; it **unifies smart cockpit, driver assistance and electric propulsion** in one integrated platform ✅. The chip has a 16-core CPU, 3-core NPU, 273 GB/s memory bandwidth and **ASIL-D** certification ✅.
- **Timing:** unveiled 28 May 2026; press reports first use on **Denza** models in **2027** 📰.
- **ADAS:** "God's Eye" across the range; BYD says more than 3.15 million cars on the road carry its ADAS hardware 📰.
- **Security (typical, for China):** mandatory **GB 44495/44496** compliance, data-localisation rules for connected cars, HSM in central computer ⚙. With cockpit + ADAS + propulsion on one platform, **isolation inside the chip** (hypervisor, safety island) becomes the most important control ⚙.

```mermaid
flowchart LR
    CLOUD["BYD cloud"] --> TCU["T-Box / 5G"]
    TCU --> XJ["Xuanji central platform<br/>(cockpit + ADAS + e-propulsion)"]
    XJ --> E["Motor, battery, chassis ECUs"]
    XJ --> S["Cameras, radar, lidar"]
```

### Toyota: Arene on the RAV4

- **Concept:** **Arene** (Woven by Toyota) is a software development platform made of an **SDK, Tools and Data** ✅. In the new RAV4 it was used for the **multimedia system's voice agent and centre display** and for **Toyota Safety Sense** ✅.
- **Architecture:** still a **domain** architecture with **separate ADAS and cockpit** implementations 📰. The cockpit uses the **Snapdragon Cockpit** platform ✅.
- **OTA:** cockpit and ADAS can be upgraded over the air, but **body and vehicle-dynamics** functions cannot 📰.
- **Security (typical):** Japan applies UN R155/R156; Arene Data collects driving data **only with driver consent** ✅; domain separation keeps the cockpit away from vehicle dynamics ⚙.

```mermaid
flowchart LR
    CLOUD["Toyota cloud / Arene Data"] --> DCM["DCM (telematics)"]
    DCM --> CKP["Cockpit domain<br/>(Snapdragon Cockpit, Arene SDK)"]
    CKP --> GW["Gateway"]
    ADAS["ADAS domain (TSS)"] --> GW
    GW --> VEH["Body, chassis, powertrain ECUs<br/>(not OTA-updatable on this model)"]
```

### Tesla: central computer + zones

- **Concept:** a central car computer with **separate infotainment and Autopilot/FSD boards** plus **body controllers** in the front, left and right of the car 📰. S&P Global credits this zonal design with **halving the wiring** and enabling ~10-hour assembly of the Model 3 📰.
- **ECUs:** Munro & Associates' teardown found the Model Y has about **half** the ECUs of a VW ID.4 or Ford Mustang Mach-E, thanks to higher integration 📰.
- **Infotainment link:** no hypervisor between IVI and Autopilot; they are **separate processors**. Vehicle commands go through a gateway function that checks signed firmware and filters messages 📰.
- **Security (public):** whole-car **signed OTA** since 2012, long-running **bug bounty**, regular participation in **Pwn2Own Automotive**, sandboxing of the browser and media stack 📰.

```mermaid
flowchart LR
    CLOUD["Tesla backend"] --> LTE["LTE modem"]
    LTE --> IVI["Infotainment computer (Linux)"]
    IVI --> GWF["Gateway function<br/>(signed firmware, filtering)"]
    AP["Autopilot / FSD computer"] --> GWF
    GWF --> BC["Front / left / right body controllers"]
    GWF --> DRV["Drive units, BMS, brakes, steering"]
```

### Mahindra: MAIA on BE 6 / XEV 9e

- **Concept:** **MAIA (Mahindra Artificial Intelligence Architecture)** is the first **Ethernet-based E/E architecture** from an Indian OEM ✅. Built with Vector: **Ethernet backbone connecting three HPCs and three zonal ECUs**, with **MICROSAR Adaptive** as the base layer on the HPCs ✅.
- **Cockpit:** first Indian deployment of the next-generation **Snapdragon Cockpit** platform and **Snapdragon Auto 5G Modem-RF** ✅; up to three screens; 60+ entertainment apps and real-time OTA ✅.
- **ADAS:** L2+ with 5 radars and a camera; sensor fusion of 12 ultrasonic sensors, 5 radars and 6 cameras ✅.
- **Security (public + typical):** India's **AIS-189 / AIS-190** become mandatory in phases (draft MoRTH rules, June 2026) 📰; AUTOSAR Adaptive brings standard **IAM, crypto and UCM** for secure OTA ⚙; Ethernet backbone allows VLAN segmentation and MACsec ⚙.

```mermaid
flowchart LR
    CLOUD["Mahindra cloud"] --> MOD["Snapdragon 5G modem"]
    MOD --> CK["Cockpit HPC<br/>(Snapdragon Cockpit)"]
    CK --- ETH(("Ethernet<br/>backbone"))
    HPC2["ADAS HPC"] --- ETH
    HPC3["Vehicle HPC"] --- ETH
    ETH --- Z1["Zonal ECU 1"]
    ETH --- Z2["Zonal ECU 2"]
    ETH --- Z3["Zonal ECU 3"]
```

---

## 5.3 What the comparison teaches

| Observation | Security consequence |
|---|---|
| Everyone is **consolidating**: BYD all-in-one, Tesla and Mahindra central + zones, Mercedes central compute, Toyota still domain-based | Fewer, bigger computers = fewer boxes to secure, but **each one is a higher-value target** |
| **Mixed criticality on one chip** (BYD, Qualcomm Ride Flex designs) | Isolation (hypervisor, SMMU, safety island) becomes a **safety and security** requirement |
| **Ethernet backbones** (Mahindra, Tesla, Mercedes) | Need VLANs, switch ACLs, **MACsec**, Ethernet IDS, not just CAN SecOC |
| **OTA everywhere**, but scope differs (Toyota: cockpit + ADAS only) | SUMS (R156 / AIS-190 / GB 44496), Uptane-style signing, A/B and rollback protection |
| **Android / Linux in the cockpit** for apps | Treat the IVI as untrusted; keep vehicle control behind an allow-list |
| **Regulation is converging**: EU/Japan/Korea R155/R156, China GB 44495/44496, India AIS-189/190 | One CSMS/SUMS process designed for all markets saves effort |

## References

- Mercedes-Benz MB.OS: https://group.mercedes-benz.com/innovation/digitalisation/connectivity/mb-os.html · CLA on MMA: https://group.mercedes-benz.com/technology/e-mobility/hybrid/drivetrains-efficiency.html
- BYD Xuanji A3 / Xuanji 2.0: Automotive World, https://www.automotiveworld.com/news/byd-stakes-its-self-driving-future-on-in-house-silicon/ · CnEVPost (Denza 2027 report), https://cnevpost.com/2026/06/28/byd-plans-2027-debut-adas-chip-denza-cars/
- Toyota Arene in RAV4: https://www.woven.toyota/en/news/20250521 · eeNews Europe (domain architecture), https://www.eenewseurope.com/en/toyota-moves-to-software-defined-architecture-with-arene-rav4-launch/ · InsideEVs (OTA scope), https://insideevs.com/news/775729/2026-toyota-rav4-phev-arene-software-ev/
- Tesla: S&P Global, https://www.spglobal.com/automotive-insights/en/blogs/2023/2/can-carmakers-assail-teslas-lead-in-ee-architecture · Munro/3IS comparison, https://insideevs.com/news/506048/tesla-ford-vw-electrical-architectures/
- Mahindra MAIA: Qualcomm, https://www.qualcomm.com/news/releases/2025/01/qualcomm-s-snapdragon-digital-chassis-solutions-power-mahindra-s · Vector collaboration, https://www.autocarpro.in/news-national/mahindra-and-vector-informatik-collaborate-for-future-ready-electric-sdv-platform-124324 · Mahindra launch annexure (sensors)
- India AIS-189/190 draft rules: https://www.autocarindia.com/industry/india-drafts-cybersecurity-rules-for-connected-vehicles-440072
