# 4. Where ECUs sit in a vehicle, and how they are protected

[← Automotive Convergent Unit](README.md)

> [!WARNING]
> **Heads-up: how this content was made.** Gathered from **publicly available documents** (supplier white papers, trade press, teardown reports, UNECE R155) **with the help of Claude**. ECU lists and locations are **typical**; every model differs.

## 4.1 Three generations of E/E architecture

```mermaid
flowchart TB
    subgraph D["1. Distributed (≈ 2000–2018): one ECU per function"]
        direction LR
        D1["Engine"] --- BUSD(("CAN / LIN /<br/>FlexRay / MOST"))
        D2["ABS/ESC"] --- BUSD
        D3["Airbag"] --- BUSD
        D4["Body"] --- BUSD
        D5["Head unit"] --- BUSD
        D6["… 70–150 ECUs"] --- BUSD
    end
    subgraph M["2. Domain (≈ 2016–2025): ECUs grouped by function"]
        direction LR
        GW["Central gateway"] --- PT["Powertrain domain"]
        GW --- CH["Chassis domain"]
        GW --- BD["Body domain"]
        GW --- IV["Cockpit / infotainment domain"]
        GW --- AD["ADAS domain"]
    end
    subgraph Z["3. Zonal + central compute (≈ 2020 onwards)"]
        direction LR
        CC["Central computer(s)<br/>(cockpit + ADAS + vehicle functions)"] --- ZF["Front zone"]
        CC --- ZL["Left zone"]
        CC --- ZR["Right zone"]
        CC --- ZB["Rear zone"]
    end
    D --> M --> Z
```

| | Distributed | Domain | Zonal |
|---|---|---|---|
| Grouped by | Function | Function (domain controllers) | **Physical location** (zones) + central computer |
| Number of ECUs | 70–150 (Mercedes said its S-Class had **more than 80**) | Fewer large domain controllers + many small ECUs | Teardowns and press report about **10–30**: e.g. Rivian reports going from **17 to 7** ECUs |
| Backbone | CAN, LIN, FlexRay, MOST | CAN-FD + Ethernet to domain controllers | **Ethernet (1–10 Gbit/s, TSN)** backbone; CAN/LIN only at the edges |
| Wiring | Up to ~3–5 km, 50–70 kg | Less | S&P Global credits the Tesla Model 3 zonal design with **halving the wiring** |
| Software updates | Rare, workshop | OTA for some domains | OTA for almost everything |
| Security challenge | Flat buses, little authentication | Gateway between domains | Few, powerful, highly connected computers: **high-value targets** |

## 4.2 Typical ECU placement (domain-style car with a convergent unit)

```mermaid
flowchart LR
    subgraph FRONT["Front / engine bay"]
        direction TB
        F1["Engine or motor / inverter ECU"]
        F2["ABS / ESC (brakes)"]
        F3["Electric power steering"]
        F4["Front radar, front camera (behind windscreen)"]
        F5["Front zone controller / body front<br/>(lights, wipers, horn)"]
    end
    subgraph CABIN["Dashboard / cabin"]
        direction TB
        C1["⭐ Convergent unit<br/>(IVI + cluster + HUD + ADAS)"]
        C2["Central gateway (or inside the unit)"]
        C3["Airbag control unit (centre tunnel)"]
        C4["HVAC, seats, steering-column module"]
        C5["Telematics unit TCU (roof / dash, near antennas)"]
        C6["OBD-II port (under dashboard)"]
    end
    subgraph SIDES["Doors and B-pillars"]
        direction TB
        S1["Door modules (windows, mirrors, locks)"]
        S2["Left / right zone controllers"]
        S3["Keyless entry / UWB anchors"]
    end
    subgraph REAR["Rear / underbody"]
        direction TB
        R1["Battery management (BMS)"]
        R2["On-board charger, DC/DC"]
        R3["Rear zone controller (tail lights, tailgate)"]
        R4["Rear radar, park sensors, rear camera"]
    end
    FRONT --- CABIN --- SIDES --- REAR
```

| Domain | Typical ECUs | Bus | Safety level |
|---|---|---|---|
| **Powertrain / EV** | Engine/motor control, inverter, transmission, BMS, on-board charger, DC/DC, thermal | CAN-FD, Ethernet | ASIL C–D |
| **Chassis** | ABS/ESC, brake-by-wire, EPS (steering), suspension, parking brake | CAN-FD, FlexRay (older) | ASIL D |
| **ADAS** | Front camera, radars, lidar, ADAS domain controller, park assist, driver monitoring | Ethernet, SerDes, CAN-FD | ASIL B–D |
| **Body / comfort** | Body controller, door/seat modules, lights, HVAC, keyless entry, wipers | CAN, LIN | QM–ASIL B |
| **Cockpit / infotainment** | **Convergent unit** (IVI, cluster, HUD), amplifier, rear-seat displays | Ethernet, SerDes, A2B audio | QM–ASIL B |
| **Connectivity** | TCU (4G/5G, eCall), V2X, Wi-Fi/BT (often inside IVI), OBD/DoIP | Ethernet, CAN | QM (eCall safety relevant) |
| **Passive safety** | Airbag control, seat-belt pretensioners, pedestrian protection | CAN, dedicated lines | ASIL D |

## 4.3 How the infotainment is connected to the rest of the car

```mermaid
flowchart LR
    CLOUD["Cloud / OEM backend"] -- "4G / 5G" --> TCU["TCU"]
    PHONE["Phone (BT, Wi-Fi, USB)"] --> IVI
    TCU -- "Ethernet (VLAN)" --> GW["Central gateway / firewall<br/>(or inside convergent unit)"]
    IVI["Convergent unit<br/>(IVI + cluster)"] -- "Ethernet (VLAN, SOME/IP)" --> GW
    GW -- "CAN-FD + SecOC" --> CHS["Chassis / brakes / steering"]
    GW -- "CAN-FD / Ethernet" --> PWT["Powertrain / BMS"]
    GW -- "CAN / LIN" --> BODY["Body / doors / HVAC"]
    GW -- "Ethernet" --> ADAS["ADAS controller / sensors"]
    OBD["OBD-II / DoIP"] -- "filtered" --> GW
    style GW fill:#fff3cd,stroke:#b80
```

**Rule:** the infotainment **never** sits on the same bus as brakes or steering. It reaches them only through the **gateway** (or the unit's own safety MCU acting as gateway), which allows a short list of messages and checks them.

## 4.4 Security measures by layer (whole vehicle)

| Layer | Measures |
|---|---|
| **1. External interfaces** | Hardened TCU/IVI, mutual TLS to backend, BT/Wi-Fi stacks patched, USB restricted, OBD access filtered and authenticated, keyless entry with **UWB distance bounding** against relay attacks |
| **2. Gateway / firewall** | Allow-list routing between domains, rate limiting, stateful Ethernet firewall, diagnostic access only after UDS **0x29** authentication |
| **3. In-vehicle networks** | **SecOC** (CMAC + freshness) on CAN/CAN-FD, **MACsec** on Ethernet links, VLAN separation, CAN-XL/CANsec on newer designs |
| **4. ECUs** | **Secure boot**, HSM / SHE for keys, secure flashing, debug locked, memory protection (MPU/MMU), hardened OS (QNX secpol, Linux/Android SELinux) |
| **5. Detection and response** | **IDS** on gateway and ECUs (AUTOSAR IdsM), logs to the OEM **VSOC**, OTA patches (R156), incident response plan |
| **6. Organisation** | CSMS per **UN R155** / **ISO/SAE 21434**, TARA per ECU and vehicle, supplier cybersecurity agreements (CIA), vulnerability disclosure, SBOM |

## 4.5 Lessons from public attacks

| Year | Case | Entry point | What it taught |
|---|---|---|---|
| 2015 | Jeep Cherokee (Miller & Valasek) | Cellular → head unit → CAN | Separate IVI from safety buses; gateway filtering; OTA patching ability |
| 2016–2020 | Tesla (Keen Lab and others) | Browser / Wi-Fi → IVI → gateway | Code signing at the gateway, sandboxing, bug bounty culture |
| 2017–2022 | Keyless relay thefts (many brands) | Radio relay of key fob | UWB distance bounding, motion-sensing fobs |
| 2023 | CAN injection via headlight wiring (Toyota RAV4 theft case, Ken Tindell analysis) | Physical access to an external CAN bus | Authenticate safety/security-relevant CAN (SecOC); don't trust "inside the car" |
| 2023–2024 | Pwn2Own Automotive (IVI, chargers, Tesla) | IVI and charger software bugs | Fuzzing, memory-safe code, faster patching |

## References

- Mercedes-Benz MB.OS page (S-Class >80 ECUs): https://group.mercedes-benz.com/innovation/digitalisation/connectivity/mb-os.html
- S&P Global, Tesla zonal architecture and wiring: https://www.spglobal.com/automotive-insights/en/blogs/2023/2/can-carmakers-assail-teslas-lead-in-ee-architecture
- ST blog "The hidden car revolution: zonal architecture": https://blog.st.com/?p=43018
- UN R155: https://unece.org/transport/documents/2021/03/standards/un-regulation-no-155-cyber-security-and-cyber-security
- Ken Tindell, "CAN Injection: keyless car theft" (2023): https://kentindell.github.io/2023/04/03/can-injection/
