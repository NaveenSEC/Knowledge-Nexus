# 01 · All Classic Platform BSW modules

[← AUTOSAR stack](README.md) · Next: [System services](02-System-Services.md)

> [!WARNING]
> **Heads-up: how this content was made.** Module names, prefixes and IDs come from the public AUTOSAR *List of Basic Software Modules* (R23-11; from R24-11 the list moved into the *General Specification of BSW Modules*). One-line purposes are written in our own words **with the help of Claude** (Anthropic's AI assistant), 15 Dec 2026. 🔐 = directly security-relevant.

> [!NOTE]
> Status markers (⚠) reflect the R24-11 and R25-11 release overviews. New since R24-11: **I2C Driver**. How the list changed release by release: [07 Release evolution](07-Release-Evolution.md).

The **module ID** is used in Det error reports (`Det_ReportError(ModuleId, InstanceId, ApiId, ErrorId)`) and in the module's `<Ma>_GetVersionInfo`. The **prefix** is used for all API names, configuration containers and files (`Can_Write`, `CanIf_Transmit`, `CanGeneral`, `Can_Cfg.h`).

## Layer map

```mermaid
flowchart LR
    A["Services<br/>System · Memory · Crypto · Communication · Off-board"] --> B["ECU abstraction<br/>Onboard device · Memory HW · Crypto HW · Comm HW · I/O HW"]
    B --> C["MCAL<br/>µC · Memory · Crypto · Comm · Wireless · I/O drivers"]
    D["Complex Drivers (span all layers)"] --> C
    E["Libraries (callable from any layer)"]
```

## 1. System services

| Module | Prefix | ID | Purpose |
|---|---|---|---|
| OS | Os | 001 | OSEK-based RTOS: tasks, ISRs, alarms, schedule tables, events, resources, **memory/timing protection** 🔐, multicore |
| RTE | Rte | 002 | Generated glue between SWCs and BSW (ports, runnables, mode switches) |
| BSW Scheduler | SchM | 130 | Calls BSW main functions, exclusive areas (part of RTE since 4.0) |
| AUTOSAR Run-Time Interface | Arti | 005 | Standard hooks for tracing / timing analysis of OS and RTE |
| ECU State Manager | EcuM | 010 | Startup, shutdown, sleep, wakeup validation; calls driver init |
| BSW Mode Manager | BswM | 042 | Rule-based mode arbitration and actions (enable comm, NvM write-all, reset) |
| COM Manager | ComM | 012 | Requests and releases communication per channel for users |
| Function Inhibition Manager | FiM | 011 | Inhibits functions depending on Dem event status (e.g. block a function after a security event) 🔐 |
| Default Error Tracer | Det | 015 | Collects development/runtime/transient errors |
| Diagnostic Event Manager | Dem | 054 | Stores DTCs, freeze frames, operation cycles; security events can be DTCs 🔐 |
| Watchdog Manager | WdgM | 013 | Alive, deadline and logical program-flow supervision 🔐 (control-flow integrity, safety) |
| Synchronized Time-Base Manager | StbM | 160 | Global time bases; provides freshness time for some SecOC schemes 🔐 |
| Time Service | Tm | 014 | Short-time measurement helpers |
| HW Test Manager (startup/shutdown) | HTMSS | 017 | Orchestrates hardware tests at start/stop (safety). ⚠ obsolete R25-11 |
| Software Cluster Connection | SwCluC | 016 | Connects separately built software clusters on one ECU |

## 2. Memory services

| Module | Prefix | ID | Purpose |
|---|---|---|---|
| NVRAM Manager | NvM | 020 | Block-based non-volatile data management, redundancy, CRC, write-all at shutdown |
| Bulk NvData Manager | BndM | 023 | Large blocks of NV data (e.g. maps) written as a whole |

## 3. Crypto services 🔐

| Module | Prefix | ID | Purpose |
|---|---|---|---|
| Crypto Service Manager | Csm | 110 | Job-based crypto API for SWCs/BSW: hash, MAC, encrypt/decrypt, AEAD, sign/verify, random, key exchange, key derivation |
| Key Manager | KeyM | 109 | Certificate handling (parse, verify chain) and crypto key sub-module (key provisioning/derivation) |
| Intrusion Detection System Manager | IdsM | 108 | Collects, filters and reports **security events** (SEv) from BSW and SWCs |

## 4. Communication services

| Module | Prefix | ID | Purpose |
|---|---|---|---|
| COM | Com | 050 | Signals ↔ I-PDUs, packing, filtering, timeouts, gateway |
| PDU Router | PduR | 051 | Routes PDUs between upper and lower modules, gateways |
| IPDU Multiplexer | IpduM | 052 | Multiplexed / container PDUs |
| Large Data COM | LdCom | 049 | Signal-less transfer of large data. ⚠ **removed R25-11** (merged into Com, "COMHandler") |
| Diagnostic Communication Manager | Dcm | 053 | UDS / OBD services; **0x27, 0x29, programming session** 🔐 |
| Diagnostic Log and Trace | Dlt | 055 | Logging and tracing over the network |
| Diagnostic over IP | DoIP | 173 | ISO 13400 diagnostics over Ethernet (optionally with TLS) 🔐 |
| Secure Onboard Communication | SecOC | 150 | Authenticates PDUs with MAC + freshness 🔐 |
| Firewall | Fw | 111 | Filters Ethernet traffic / PDUs by rules 🔐 |
| MACsec Key Agreement | Mka | 151 | IEEE 802.1X MKA for MACsec on Ethernet 🔐 |
| CAN Transport Layer | CanTp | 035 | ISO 15765-2 segmentation |
| FlexRay ISO TP | FrTp | 036 | ISO 10681-2 |
| FlexRay AUTOSAR TP | FrArTp | 038 | AUTOSAR FlexRay TP |
| SAE J1939 TP | J1939Tp | 037 | J1939 transport |
| SAE J1939 Dcm | J1939Dcm | 058 | J1939 diagnostics |
| SAE J1939 Nm | J1939Nm | 034 | J1939 address claiming |
| SAE J1939 Request Manager | J1939Rm | 059 | J1939 request handling |
| IEEE 1722 TP | IEEE1722Tp | 131 | AVB/TSN streams |
| SOME/IP Transport Protocol | SomeIpTp | 177 | Segmentation of large SOME/IP messages |
| Socket Adaptor | SoAd | 056 | PDUs ↔ sockets |
| TCP/IP stack | TcpIp | 170 | IPv4/IPv6, TCP, UDP, ARP/NDP, DHCP, **TLS** 🔐 |
| Service Discovery | Sd | 171 | SOME/IP-SD |
| Data Distribution Service | Dds | 047 | DDS on CP |
| COM based Transformer | ComXf | 175 | Serialises data for transformer chains |
| SOME/IP Transformer | SomeIpXf | 174 | SOME/IP serialisation |
| E2E Transformer | E2EXf | 176 | End-to-end protection (safety; **not** security) |
| Network Management Interface | Nm | 029 | Generic NM coordination |
| CAN NM / FlexRay NM / UDP NM | CanNm / FrNm / UdpNm | 031 / 032 / 033 | Bus-specific network management |
| CAN / LIN / FlexRay / Ethernet State Manager | CanSM / LinSM / FrSM / EthSM | 140 / 141 / 142 / 143 | Bus state machines (incl. bus-off recovery) |
| Time sync over CAN / FlexRay / Ethernet | CanTSyn / FrTSyn / EthTSyn | 161 / 163 / 164 | Time synchronisation (authenticated time messages possible) 🔐 |
| XCP | Xcp | 212 | Measurement and calibration (**must be locked/authenticated in production**) 🔐 |
| Bus Mirroring | Mirror | 048 | Copies bus traffic to a diagnostic channel |
| Charging Manager | ChrgM | 215 | EV charging communication (ISO 15118) 🔐 |

## 5. Off-board communication services (V2X)

| Module | Prefix | ID | Purpose |
|---|---|---|---|
| V2X Basic Transport / GeoNetworking / Facilities / Management / Data Manager | V2xBtp / V2xGn / V2xFac / V2xM / V2xDM | 183 / 182 / 184 / 185 / 186 | ETSI ITS-G5 stack. ⚠ obsolete R25-11 |
| Chinese V2X Management / Message / Network / Security | CnV2xM / CnV2xMsg / CnV2xNet / CnV2xSec | 193 / 190 / 191 / 192 | Chinese C-V2X stack (security part uses SM2/SM3 profiles, see [SM algorithms](../06_Cryptography/docs/09-chinese-sm-algorithms.md)) 🔐. ⚠ obsolete R25-11 |

## 6. ECU abstraction layer

| Module | Prefix | ID | Group | Purpose |
|---|---|---|---|---|
| Watchdog Interface | WdgIf | 043 | Onboard device | Selects internal/external watchdog |
| Memory Abstraction Interface | MemIf | 022 | Memory HW | Selects Fee or Ea for NvM |
| Flash EEPROM Emulation | Fee | 021 | Memory HW | Emulates EEPROM in data flash (sectors, wear levelling) |
| EEPROM Abstraction | Ea | 040 | Memory HW | Uniform access to EEPROM |
| Memory Access | MemAcc | 041 | Memory HW | New memory stack: address-based access to any memory (also for FOTA) |
| Crypto Interface | CryIf | 112 | Crypto HW 🔐 | Routes Csm jobs to crypto driver objects; key mapping |
| CAN / LIN / FlexRay / Ethernet Interface | CanIf / LinIf / FrIf / EthIf | 060 / 062 / 061 / 065 | Comm HW | Bus interfaces (LinIf includes LIN TP) |
| TTCAN Interface | TtcanIf | 066 | Comm HW | Time-triggered CAN. ⚠ **removed R25-11** |
| LSDU Router | LSduR | 132 | Comm HW | Routing for link-layer SDUs |
| CAN / CAN XL / LIN / FlexRay / Ethernet transceiver | CanTrcv / CanXLTrcv / LinTrcv / FrTrcv / EthTrcv | 070 / 072 / 064 / 071 / 073 | Comm HW | Transceiver control, wake-up |
| Ethernet Switch Driver | EthSwt | 089 | Comm HW | Switch configuration, port mirroring, VLANs 🔐 |
| Wireless Ethernet Transceiver | WEthTrcv | 074 | Wireless Comm HW | Wi-Fi transceiver. ⚠ obsolete R25-11 |
| I/O HW Abstraction | (no prefix, project-specific) | 254 | I/O HW | Maps ECU signals to MCAL channels |

## 7. MCAL (microcontroller abstraction layer)

| Module | Prefix | ID | Group | Purpose |
|---|---|---|---|---|
| MCU Driver | Mcu | 101 | µC | **Clocks (PLL), RAM sections, reset reason, low-power modes** (there is no separate "clock driver") |
| GPT Driver | Gpt | 100 | µC | General-purpose timers |
| Watchdog Driver | Wdg | 102 | µC | Internal watchdog |
| Core Test | CorTst | 103 | µC | CPU core self-test |
| Flash Driver | Fls | 092 | Memory | Erase/write/read flash. ⚠ **obsolete R24-11, removed R25-11** → use Mem + MemAcc |
| EEPROM Driver | Eep | 090 | Memory | (External) EEPROM. ⚠ **obsolete R24-11, removed R25-11** → Mem + MemAcc |
| Memory Driver | Mem | 091 | Memory | New memory stack driver since R21-11 (with MemAcc); one driver per memory device |
| RAM Test | RamTst | 093 | Memory | RAM self-test |
| Flash Test | FlsTst | 104 | Memory | Flash signature / CRC test |
| Crypto Driver | Crypto | 114 | Crypto 🔐 | Implements primitives in SW or forwards to HSM/SHE hardware |
| CAN / CAN XL / LIN / FlexRay / Ethernet Driver | Can / CanXL / Lin / Fr / Eth | 080 / 085 / 082 / 081 / 088 | Comm | Bus controllers |
| TTCAN Driver | Ttcan | 084 | Comm | Time-triggered CAN. ⚠ **removed R25-11** |
| SPI Handler Driver | Spi | 083 | Comm | SPI jobs/sequences (also to external HSM / secure element 🔐) |
| I2C Driver (R24-11) | (see R24-11 SWS I2CDriver) | – | Comm | I2C bus driver (secure elements, TPMs, sensors); new in R24-11, ID not in the R23-11 list |
| Wireless Ethernet Driver | WEth | 087 | Wireless | Wi-Fi controller. ⚠ obsolete R25-11 |
| CellularV2X Driver | CV2x | 189 | Wireless | C-V2X radio. ⚠ obsolete R25-11 |
| Port / DIO / ADC / PWM / ICU / OCU Driver | Port / Dio / Adc / Pwm / Icu / Ocu | 124 / 120 / 123 / 121 / 122 / 125 | I/O | Pin mux, digital I/O, analog, PWM, input capture, output compare |

## 8. Complex Drivers

| Module | Prefix | ID | Purpose |
|---|---|---|---|
| Complex Drivers | (project-specific) | 255; custom 2048–4095 | Anything not standardised: sensor drivers with tight timing, **HSM IPC extensions, FBL jump, debug-unlock handling** 🔐 |

## 9. Libraries

| Library | Prefix | ID | Purpose |
|---|---|---|---|
| CRC | Crc | 201 | CRC8/16/32/64 (integrity against errors, **not** attacks) |
| E2E | E2E | 207 | E2E profiles (safety) |
| BFx / EFx / IFl / IFx / MFl / MFx | Bfx / Efx / Ifl / Ifx / Mfl / Mfx | 205 / 208 / 209 / 213 / 210 / 211 | Bit, extended, interpolation (float/fixed) and math (float/fixed) functions |
| BSW Multicore | Bmc | 214 | Atomic operations / multicore helpers |

Special header files: `Std_Types.h` (197), `Platform_Types.h` (199), `ComStack_Types.h` (196), `MemMap.h` (195). Note: the old **Crypto Abstraction Library (Cal)** and **Compiler abstraction** were removed in recent releases.

## 10. Security-relevant modules at a glance

```mermaid
flowchart LR
    subgraph CORE["Crypto core"]
        Csm --> CryIf --> Crypto --> HSM[(HSM)]
        KeyM --> Csm
    end
    SecOC --> Csm
    Dcm -- "0x27 / 0x29" --> Csm
    Dcm -- "0x29 certificates" --> KeyM
    TcpIp -- "TLS" --> Csm
    Mka -- "MACsec" --> Csm
    IdsM -- "security events" --> PduR["PduR → IdsR (backend)"]
    SecOC -. "SEv: MAC fail" .-> IdsM
    Dcm -. "SEv: auth fail" .-> IdsM
    Fw -. "SEv: dropped" .-> IdsM
    Os -. "memory protection" .-> Os
    WdgM -. "program-flow supervision" .-> WdgM
```

## References

- AUTOSAR CP R23-11 *List of Basic Software Modules* (doc. 150): https://www.autosar.org/fileadmin/standards/R23-11/CP/AUTOSAR_CP_TR_BSWModuleList.pdf
- AUTOSAR CP R25-11 *General Specification of Basic Software Modules* (doc. 578): https://www.autosar.org/fileadmin/standards/R25-11/CP/AUTOSAR_CP_SWS_BSWGeneral.pdf
