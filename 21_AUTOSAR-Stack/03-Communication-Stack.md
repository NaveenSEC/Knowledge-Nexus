# 03 · Communication stack: from a signal to the wire

[← System services](02-System-Services.md) · Next: [Memory stack](04-Memory-Stack.md)

> [!WARNING]
> **Heads-up: how this content was made.** Paraphrased from public AUTOSAR SWS documents (Com, PduR, CanIf, CanTp, SoAd, DoIP, Dcm, SecOC, Firewall, Mka) **with the help of Claude** (Anthropic's AI assistant), 15 Dec 2026.

## 1. Big picture

```mermaid
flowchart TB
    SWC["SWCs (via RTE)"] --> Com
    SWC --> Dcm
    SWC --> Xf["Transformers<br/>SomeIpXf, ComXf, E2EXf"]
    Xf --> Com
    Com --> PduR
    Dcm --> PduR
    Dlt --> PduR
    IdsM --> PduR
    PduR <--> SecOC
    PduR --> IpduM
    PduR --> CanTp
    PduR --> CanIf
    PduR --> LinIf
    PduR --> FrIf
    PduR --> FrTp
    PduR --> SoAd
    PduR --> DoIP
    CanTp --> CanIf
    DoIP --> SoAd
    SoAd --> TcpIp
    TcpIp --> EthIf
    Fw["Firewall (R23-11)"] -.-> EthIf
    Mka["Mka / MACsec"] -.-> EthIf
    CanIf --> Can --> CanTrcv["CanTrcv"]
    LinIf --> Lin
    FrIf --> Fr
    EthIf --> Eth --> EthTrcv
    EthIf --> EthSwt
    subgraph SM["State + network management"]
        ComM --> CanSM & EthSM & LinSM & FrSM
        Nm --> CanNm & UdpNm & FrNm
    end
```

**SecOC sits as an upper layer of PduR and a lower layer of PduR at the same time**: PduR sends the *authentic PDU* up to SecOC, SecOC adds freshness + MAC and gives the *secured PDU* back to PduR, which routes it to CanIf / SoAd.

## 2. One CAN frame, transmit path (with SecOC)

```mermaid
sequenceDiagram
    participant S as SWC
    participant C as Com
    participant P as PduR
    participant O as SecOC
    participant M as Csm/CryIf/Crypto(HSM)
    participant I as CanIf
    participant D as Can driver
    S->>C: Rte_Write → Com_SendSignal(speed)
    C->>C: Pack signal into I-PDU, transmission mode (cyclic/direct)
    C->>P: PduR_ComTransmit(authentic PDU id)
    P->>O: SecOC_IfTransmit (copy into buffer)
    O->>O: SecOC_MainFunctionTx: get freshness (FVM callout)
    O->>M: Csm_MacGenerate(DataID ‖ authentic PDU ‖ freshness)
    M-->>O: MAC (e.g. 128-bit CMAC)
    O->>O: Build secured PDU = authentic PDU ‖ truncated FV ‖ truncated MAC
    O->>P: PduR_SecOCTransmit(secured PDU)
    P->>I: CanIf_Transmit
    I->>D: Can_Write(hth, PduInfo)
    D-->>I: CanIf_TxConfirmation
    I-->>P: confirmation → SecOC → PduR → Com
```

## 3. Diagnostic path (UDS over CAN or DoIP)

```mermaid
flowchart LR
    T["Tester"] --> CAN["CAN: CanIf → CanTp"] --> PduR
    T --> ETH["Ethernet: EthIf → TcpIp(+TLS) → SoAd → DoIP"] --> PduR
    PduR --> Dcm
    Dcm --> DSL["DSL: session, timing, 0x27/0x29 state"]
    Dcm --> DSD["DSD: service table, checks session + security level + authentication role"]
    Dcm --> DSP["DSP: service processing → DIDs, routines, memory, Dem"]
    DSP --> FBL["0x10 02: set flag + reset into FBL"]
```

## 4. Module notes with security relevance

| Module | Key configuration | Security notes |
|---|---|---|
| Com | I-PDUs, signals, groups, timeouts, transmission modes | Receive deadline monitoring detects suppressed messages; R24-11 adds security events |
| PduR | Routing paths, gateway, buffers | Gateway routing table = diagnostic/firewall policy in central gateways |
| SecOC | Tx/Rx PDU processing, auth info length, freshness length, Csm job refs, verification status propagation | See [06 §2](06-HSM-Integration.md#2-secoc-integration) |
| CanIf | Hardware objects, PDUs, ID ranges, software filtering | Drop unknown IDs; R24-11 security events (e.g. unexpected PDU) |
| CanTp | N_SDU, block size, STmin, timeouts | Limit buffer sizes (DoS) |
| CanSM | Bus-off recovery | Bus-off attack detection → IdsM |
| TcpIp | Sockets, IP, ARP/NDP, DHCP, **TLS** connections | TLS uses Csm jobs and KeyM certificates; R24-11 SEv |
| SoAd | Socket connections, PDU routes | Bind only needed ports |
| DoIP | Activation lines, routing activation, authentication | Routing activation with authentication; use TLS (DoIP port 3496) |
| Dcm | Sessions, security levels (0x27), **authentication (0x29)**, DIDs, routines | See [06 §4](06-HSM-Integration.md#4-secure-diagnostics-0x27-and-0x29); R23-11 secure variant coding |
| Fw | Rules: stateless, stateful, DPI, rate limits | Since R23-11; reports to IdsM |
| Mka + Eth* | MACsec SecY, CAK/CKN via Csm/KeyM | Since R22-11; reworked R25-11 |
| Sd | SOME/IP-SD, **Secure SOME/IP ACL** (R23-11) | Only listed partners offer/subscribe |
| Xcp | Calibration, measurement | Seed/key or disable in production |
| CanTSyn/EthTSyn/FrTSyn | Time sync, **authenticated time** (R22-11) | Protect time if used for freshness |
| Nm | Network management | NM messages can keep ECUs awake (battery drain attack) → plausibility |

## References

- AUTOSAR CP R25-11 SWS documents (Com, PduR, SecOC, Dcm, Firewall, MACsecKeyAgreement, TcpIp), https://www.autosar.org/fileadmin/standards/R25-11/CP/
- AUTOSAR CP *Layered Software Architecture* (communication stack chapter)
