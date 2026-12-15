# 07 · How the Classic stack evolved: R21-11 → R25-11

[← AUTOSAR stack](README.md) · [Module list](01-Module-List.md) · [HSM integration](06-HSM-Integration.md)

> [!WARNING]
> **Heads-up: how this content was made.** Summarised from the public AUTOSAR **Classic Platform Release Overview** documents of R21-11, R22-11, R23-11, R24-11 and R25-11 (autosar.org) **with the help of Claude** (Anthropic's AI assistant), 15 Dec 2026. Only changes named in those overviews are listed; read the change history of each SWS for the full detail. "Obsolete" = still published but no longer maintained; "removed" = no longer released.

AUTOSAR publishes **one release per year in November** (`Ryy-11`). The five most recent:

```mermaid
timeline
    title Classic Platform: what each release added
    R21-11 : Memory stack rework (MemAcc + Mem)
           : 10BASE-T1S Ethernet
           : CP flexibility (software clusters)
           : IdsM timestamp + signature
    R22-11 : MACsec + MKA
           : CAN XL driver + transceiver
           : Secure global time sync
           : Chinese C-V2X + V2X DataManager
           : DDS on CP, compiler abstraction removed
    R23-11 : Firewall for CP
           : Secure SOME/IP ACL
           : Charging Manager (ISO 15118-2)
           : IEEE 1722 TP, LSduR
           : Time validation, Dcm secure variant coding
    R24-11 : I2C driver, MSF library
           : Csm/Crypto key wrap / unwrap
           : IdsM severity, storage, new reporting API
           : Security events in CanIf, Com, TcpIp, Dcm
           : Fls/Eep drivers obsolete, module list moved
    R25-11 : MACsec rework across Ethernet stack
           : COMHandler (LdCom merged into Com)
           : Crypto driver secure-boot security events
           : IdsM MAC/signature authenticators
           : SecOC RS moved to Foundation
           : V2X, WEth, HW Test Manager obsolete
```

## 1. Release by release

### R21-11

| Area | Change |
|---|---|
| New SWS | **Memory Access (MemAcc)** and **Memory Driver (Mem)**: the memory stack rework, aimed at use cases such as OTA updates |
| Concepts | 10BASE-T1S Ethernet (incl. multidrop); CP flexibility (signal and SOME/IP communication from applicative software clusters); rework of partial-network (PNC) handling in ComM/Nm; Service Discovery harmonisation; E2E for fields |
| Security | **IdsM**: timestamp and signature sub-containers, new internal security events for communication errors. Crypto Driver / Csm: clarifications on SHE key formats and random seeding. Diagnostic Extract Template: support for the **Authentication (0x29)** service |
| Obsolete | Compiler Abstraction; Safety Extensions; Requirements on AUTOSAR Features |

### R22-11

| Area | Change |
|---|---|
| New SWS | **MACsec Key Agreement (Mka)**; **CAN XL** driver and transceiver functionality; Data Distribution Service (DDS) on CP; Chinese V2X (Message, Network, Management, **Security**); V2X Data Manager; Cellular V2X driver |
| Concepts | MACsec (layer-2 security) + MKA; CAN XL; **secure global time synchronisation** (integrity and authenticity of time on CAN, FlexRay, Ethernet); Chinese C-V2X day-1 use cases; Deterministic communication with TSN |
| Removed | **Compiler Abstraction** (no more `FUNC()`/`P2VAR()` macros required); Safety Extensions |
| General | Security events chapter added to the BSW General specification |

### R23-11

| Area | Change |
|---|---|
| New SWS | **Firewall for Classic Platform (Fw)**; IEEE 1722 Transport Protocol; Link-layer SDU Router (LSduR); **Charging Manager (ChrgM)** |
| Concepts | Charging interface (ISO 15118-2); **Secure SOME/IP ACL** (only listed, authenticated partners may offer/subscribe/consume a service); **Firewall** (stateless, stateful, deep packet inspection, rate filtering, reports to IdsM); time validation; Service Discovery control from application |
| Security details | IdsM: qualified event buffer. Mka: security events. **Dcm: secure variant coding and authentication TransmitCertificate**. KeyM: more certificate encodings. Csm: **AES key wrap** |
| Removed | Requirements on Free Running Timer; Explanation of Interrupt Handling |

### R24-11

| Area | Change |
|---|---|
| New SWS | **I2C Driver**; MSF library; functional-safety protocol handler for SAE J1939 |
| Security details | Crypto Driver: **KeyWrap/KeyUnwrap** primitives, multicore/partition support. Csm: `Csm_JobKeyWrap`, `Csm_JobKeyUnwrap`, `CRYPTO_E_KEY_EMPTY`, custom error code. KeyM: security events. **IdsM**: context-data versioning, new reporting API, event storage, **severity levels**, BswM control of QSEv transmission. Firewall: reception via LSduR instead of TcpIp. Mka: Csm encrypt jobs. **Security events added to CanIf, Com, TcpIp and Dcm** |
| Obsolete | **Flash Driver (Fls)** and **EEPROM Driver (Eep)** SWS (successor: Mem + MemAcc) |
| Moved | List of BSW modules moved into the *General Specification of BSW Modules* |
| Reworked | Offset time bases removed from StbM and the time-sync modules |

### R25-11 (current)

| Area | Change |
|---|---|
| New | DDS Transformer; Vehicle Data Protocol (VDP) remote; CP workflow example |
| Concepts | **Revised MACsec** support across Mka, Eth, EthIf, EthSwt, EthTrcv; **COMHandler** (LdCom merged into Com); time sync over CAN split into a Foundation protocol + CP SWS; DDS support |
| Security details | **SecOC requirements moved to Foundation** (shared with Adaptive), CP SecOC SWS revised. **Crypto Driver: security events for secure boot**. Csm: crypto-driver profiles for KeyM certificate elements. KeyM: optional NvM interfaces, security events changed. **IdsM: MAC and signature authenticators** for reported events, retry handling, BSW reporting-mode API. Firewall: updated context data |
| Obsolete | All V2X and Chinese V2X modules; Cellular V2X driver; Wireless Ethernet driver + transceiver; **HW Test Manager** |
| Removed | **Flash Driver**, **EEPROM Driver**, **TTCAN** driver + interface, **Large Data COM** |

## 2. How the stack picture changed

```mermaid
flowchart LR
    subgraph R21["Memory stack R21-11 and before"]
        direction TB
        N1[NvM] --> M1[MemIf] --> F1[Fee / Ea] --> D1[Fls / Eep]
    end
    subgraph R25["Memory stack R25-11"]
        direction TB
        N2[NvM / BndM] --> M2[MemIf] --> F2[Fee / Ea] --> A2[MemAcc] --> D2["Mem<br/>(one driver per memory device)"]
        OTA["FOTA / FBL-like users"] --> A2
    end
```

```mermaid
flowchart LR
    subgraph OLD["Security modules R21-11"]
        Csm1[Csm] --- CryIf1[CryIf] --- Cr1[Crypto]
        KeyM1[KeyM]
        SecOC1[SecOC]
        IdsM1["IdsM (basic)"]
    end
    subgraph NEW["Security modules R25-11"]
        Csm2["Csm (+ key wrap)"] --- CryIf2[CryIf] --- Cr2["Crypto (+ secure-boot SEv, key wrap)"]
        KeyM2["KeyM (+ SEv, NvM)"]
        SecOC2["SecOC (RS in Foundation)"]
        IdsM2["IdsM (severity, storage,<br/>MAC/signature authenticator)"]
        Fw2["Firewall (R23-11)"]
        Mka2["MKA / MACsec (R22-11, reworked R25-11)"]
        ACL["Secure SOME/IP ACL (R23-11)"]
        TS["Secured time sync (R22-11)"]
    end
    OLD ==> NEW
```

## 3. Module status matrix

| Module | R21-11 | R22-11 | R23-11 | R24-11 | R25-11 |
|---|---|---|---|---|---|
| MemAcc / Mem | **new** | ✔ | ✔ | ✔ | ✔ |
| Fls / Eep | ✔ | ✔ | ✔ | obsolete | **removed** |
| Compiler abstraction | obsolete | **removed** | – | – | – |
| Mka (MACsec) | – | **new** | ✔ | ✔ | reworked |
| CanXL / CanXLTrcv | – | **new** | ✔ | ✔ | ✔ |
| Dds (CP) | – | **new** | ✔ | ✔ | ✔ (+ DDS transformer) |
| V2X / CnV2x* / CV2x | (V2X earlier) | **new** (CN, DM, CV2x) | ✔ | ✔ | obsolete |
| Fw (Firewall) | – | – | **new** | changed (LSduR) | ✔ |
| IEEE1722Tp, LSduR | – | – | **new** | ✔ | ✔ |
| ChrgM | – | – | **new** | renamed spec (ISO15118 Charging) | ✔ |
| I2C driver | – | – | – | **new** | ✔ |
| LdCom | ✔ | ✔ | ✔ | ✔ | **removed** (merged into Com) |
| Ttcan / TtcanIf | ✔ | ✔ | ✔ | ✔ | **removed** |
| WEth / WEthTrcv, HTMSS | ✔ | ✔ | ✔ | ✔ | obsolete |
| SecOC | ✔ | ✔ | ✔ | minor | RS moved to Foundation |
| IdsM | timestamp, signature | ✔ | qualified buffer | severity, storage, API | MAC/signature authenticator |

## 4. What this means for a project

| If you … | Then |
|---|---|
| Start a new ECU in 2026–2027 | Pick R23-11 or later to get Firewall, Secure SOME/IP ACL, IdsM improvements; R24-11+ for key wrap; check which release your MCAL/BSW vendor actually supports |
| Still use Fls/Eep drivers | They are removed from R25-11: plan migration to MemAcc + Mem, or stay on an older release baseline for that ECU |
| Use compiler-abstraction macros | Allowed by vendors, but not part of the standard since R22-11 |
| Need security events for R155 monitoring | R24-11 added SEv in CanIf, Com, TcpIp, Dcm; R25-11 adds secure-boot SEv in the Crypto driver and authenticated IdsM reports |
| Need MACsec | R22-11 minimum; R25-11 has the reworked integration across the Ethernet stack |
| Build for China V2X | The CN V2X modules are obsolete in R25-11: discuss the strategy with your vendor |

## References

- AUTOSAR CP Release Overview: [R21-11](https://www.autosar.org/fileadmin/standards/R21-11/CP/AUTOSAR_TR_ClassicPlatformReleaseOverview.pdf) · [R22-11](https://www.autosar.org/fileadmin/standards/R22-11/CP/AUTOSAR_TR_ClassicPlatformReleaseOverview.pdf) · [R23-11](https://www.autosar.org/fileadmin/standards/R23-11/CP/AUTOSAR_CP_TR_ReleaseOverview.pdf) · [R24-11](https://www.autosar.org/fileadmin/standards/R24-11/CP/AUTOSAR_CP_TR_ReleaseOverview.pdf) · [R25-11](https://www.autosar.org/fileadmin/standards/R25-11/CP/AUTOSAR_CP_TR_ReleaseOverview.pdf)
