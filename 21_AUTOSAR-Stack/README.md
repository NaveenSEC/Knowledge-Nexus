# AUTOSAR stack: every module, layer by layer, and how the HSM plugs in

> [!WARNING]
> **Heads-up: how this content was made.** Written from **public AUTOSAR documents** (List of Basic Software Modules, Layered Software Architecture, SWS specifications of R22-11 to R25-11, freely downloadable from autosar.org) **with the help of Claude** (Anthropic's AI assistant), 15 Dec 2026. AUTOSAR texts are paraphrased, not copied. Configuration parameter names follow the public SWS documents; your configuration tool (Vector DaVinci, EB tresos, ETAS ISOLAR, …) may show them slightly differently. No vendor MCAL or HSM-firmware NDA content is included.

AUTOSAR **Classic Platform (CP)** is the standard software architecture for microcontroller ECUs. The current release is **R25-11** (published 27 Nov 2025). This folder walks through **all standardised Basic Software (BSW) modules**, from the application software components at the top down to the microcontroller drivers, and then shows how to integrate an **HSM** for secure boot, SecOC, secure diagnostics and secure debug.

| Page | What you get |
|---|---|
| [01 Module list](01-Module-List.md) | All 115 CP modules + 9 libraries with prefix, module ID, layer and one-line purpose; security-relevant ones marked |
| [02 System services](02-System-Services.md) | Os, EcuM, BswM, SchM/RTE, Det, Dem, FiM, WdgM, StbM, Tm, ComM, … with startup/shutdown sequence |
| [03 Communication stack](03-Communication-Stack.md) | CAN, LIN, FlexRay, Ethernet paths; PduR, Com, TP, SoAd, DoIP, Dcm, Nm, state managers, SecOC position, Firewall, MACsec |
| [04 Memory stack](04-Memory-Stack.md) | NvM → MemIf → Fee/Ea → Fls/Eep, MemAcc/Mem, BndM, memory tests |
| [05 MCAL, I/O and libraries](05-MCAL-and-IO.md) | Mcu (clocks, resets), Port, Dio, Adc, Pwm, Icu, Ocu, Gpt, Wdg, Spi, bus drivers, test drivers, IoHwAb, Complex Drivers, libraries, init order |
| [06 HSM integration](06-HSM-Integration.md) | Crypto stack (Csm/CryIf/Crypto/KeyM), HSM IPC, configuring **secure boot, SecOC, UDS 0x27/0x29, secure debug (JTAG), IdsM, secure flashing**, with diagrams and checklists |
| [07 Release evolution](07-Release-Evolution.md) | Last five releases **R21-11 → R25-11**: what was added, made obsolete or removed, how the memory and security stacks changed, module status matrix |
| [08 Run on Raspberry Pi / Dragon Q6A](08-Run-on-Raspberry-Pi-and-Dragon.md) | What runs where, two-board **SecOC over CAN** (SocketCAN) between Pi and Dragon, attack demos, configuration knobs |
| [hsm-integration-examples/](hsm-integration-examples/README.md) | Buildable C examples (Visual Studio, CMake, make; no libraries): Csm MAC/verify, SecOC + freshness manager, Dcm seed/key via HSM, secure-boot gating, `secoc_node` |

Related pages: [AUTOSAR security overview and Pi 4 lab](../05_Operating-System/AUTOSAR/README.md) · [Secure flashing](../03_Security-Architecture/Secure-Flashing/README.md) · [HSM hardware deep dive](../04_Hardware-Security-Module/Hardware-Deep-Dive/README.md) · [Regulations mapping](../03_Security-Architecture/Security-Concepts/Regulations-Mapping.md)

## The layered architecture in one picture

```mermaid
flowchart TB
    subgraph APP["Application layer"]
        SWC1["SWC: application"]
        SWC2["SWC: sensor/actuator"]
        SWC3["SWC: FVM / security apps"]
    end
    RTE["RTE (Runtime Environment) + SchM (BSW scheduler)"]
    subgraph SRV["Services layer"]
        direction LR
        SYS["System services<br/>Os, EcuM, BswM, Det, Dem, FiM,<br/>WdgM, StbM, Tm, ComM"]
        MEMS["Memory services<br/>NvM, BndM"]
        CRYS["Crypto services<br/>Csm, KeyM, IdsM"]
        COMS["Communication services<br/>Com, PduR, Dcm, SecOC, CanTp,<br/>DoIP, SoAd, TcpIp, Nm, *SM, Xcp"]
    end
    subgraph ECUAB["ECU abstraction layer"]
        direction LR
        OBD["Onboard device abstr.<br/>WdgIf"]
        MEMA["Memory HW abstr.<br/>MemIf, Fee, Ea, MemAcc"]
        CRYA["Crypto HW abstr.<br/>CryIf"]
        COMA["Comm. HW abstr.<br/>CanIf, LinIf, FrIf, EthIf,<br/>transceivers, EthSwt"]
        IOA["I/O HW abstraction<br/>IoHwAb"]
    end
    subgraph MCAL["Microcontroller abstraction layer (MCAL)"]
        direction LR
        MCD["µC drivers<br/>Mcu, Gpt, Wdg, CorTst"]
        MEMD["Memory drivers<br/>Fls, Eep, Mem, RamTst, FlsTst"]
        CRYD["Crypto drivers<br/>Crypto"]
        COMD["Comm. drivers<br/>Can, Lin, Fr, Eth, Spi"]
        IOD["I/O drivers<br/>Port, Dio, Adc, Pwm, Icu, Ocu"]
    end
    CDD["Complex Drivers<br/>(e.g. HSM IPC, FBL jump,<br/>debug unlock)"]
    HW["Microcontroller + HSM / SHE"]
    APP --> RTE --> SRV --> ECUAB --> MCAL --> HW
    RTE --> CDD --> HW
    CRYD -. "IPC / mailbox" .-> HW
```

**Reading rule:** upper layers never touch hardware directly; only MCAL and Complex Drivers do. The crypto stack follows the same rule: a SWC calls **Csm** through the RTE, Csm calls **CryIf**, CryIf calls the **Crypto driver**, and the Crypto driver talks to the **HSM** through its mailbox. Keys stay inside the HSM.

## Classic vs Adaptive (where the same functions live)

| Function | Classic Platform module | Adaptive Platform functional cluster |
|---|---|---|
| Crypto | Csm, CryIf, Crypto, KeyM | `ara::crypto` (Crypto) |
| Secure communication | SecOC, TLS (TcpIp), MACsec (Mka) | SecOC, TLS, IPsec via Communication Management |
| Diagnostics | Dcm, Dem | Diagnostic Management (`ara::diag`) |
| Intrusion detection | IdsM | Intrusion Detection System Manager |
| Software update | (FBL outside AUTOSAR) + Dcm | Update and Configuration Management (UCM) |
| Access control | Os memory protection, Fw | Identity and Access Management (IAM) |
| State handling | EcuM, BswM | State Management, Execution Management |
| Logging | Dlt | Log and Trace (`ara::log`) |

## Learning order

1. [Module list](01-Module-List.md): know the names and layers.
2. [System services](02-System-Services.md): how the ECU starts (EcuM) and switches modes (BswM).
3. [Communication stack](03-Communication-Stack.md): follow one PDU from Com to the CAN driver and back.
4. [Memory stack](04-Memory-Stack.md) and [MCAL](05-MCAL-and-IO.md).
5. [HSM integration](06-HSM-Integration.md): crypto stack, then SecOC, secure boot, 0x29, secure debug.
6. [Release evolution](07-Release-Evolution.md): what changed in R21-11 … R25-11 and what that means for your baseline.
7. Build and run the [examples](hsm-integration-examples/README.md), then the [two-board lab on Pi / Dragon](08-Run-on-Raspberry-Pi-and-Dragon.md) and the [Pi 4 AUTOSAR lab](../05_Operating-System/AUTOSAR/AUTOSAR-on-Raspberry-Pi-4.md).

## References

- AUTOSAR CP R25-11 documents: https://www.autosar.org/fileadmin/standards/R25-11/CP/ (Release Overview, BSW General incl. list of modules, Layered Software Architecture, SWS documents)
- AUTOSAR CP R23-11 *List of Basic Software Modules* (TR BSWModuleList, doc. 150)
