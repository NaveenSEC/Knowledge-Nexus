# 06 · Integrating the HSM into the AUTOSAR stack: crypto stack, SecOC, secure boot, 0x27/0x29, secure debug, IdsM, secure flashing

[← MCAL and I/O](05-MCAL-and-IO.md) · [Release evolution](07-Release-Evolution.md) · [Examples (C, tested)](hsm-integration-examples/README.md) · [Run on Pi / Dragon](08-Run-on-Raspberry-Pi-and-Dragon.md)

> [!WARNING]
> **Heads-up: how this content was made.** Written from **public AUTOSAR SWS documents** (Csm, CryIf, Crypto Driver, KeyM, SecOC, Dcm, IdsM, BswM) and public HSM vendor overviews **with the help of Claude** (Anthropic's AI assistant), 15 Dec 2026. Parameter names follow the SWS (R22-11 to R25-11); tools may differ slightly. **HSM firmware interfaces, key formats, lifecycle commands and debug-unlock protocols of real chips are NDA** (NXP HSE, Infineon HSM / CSRM, Renesas ICU-M, ST): only generic placeholders are used. ⛔ marks irreversible steps.

## 0. Who does what

```mermaid
flowchart TB
    subgraph HOST["Host cores (AUTOSAR CP)"]
        SWC["SWCs: FVM, security apps"] --> RTE
        RTE --> Csm
        SecOC --> Csm
        Dcm --> Csm
        Dcm --> KeyM
        TcpIp["TcpIp (TLS)"] --> Csm
        KeyM --> Csm
        Csm --> CryIf
        CryIf --> CrySW["Crypto driver (SW)<br/>e.g. hashing on host"]
        CryIf --> CryHW["Crypto driver (HSM)<br/>vendor-supplied"]
        CDD["CDD: secure-boot status,<br/>lifecycle, debug unlock, FBL jump"]
        IdsM
        BswM
    end
    subgraph HSMB["HSM / secure enclave"]
        FW["HSM firmware<br/>(vendor or 3rd party: e.g. CycurHSM, vHSM, HSE FW)"]
        KS[("Key store<br/>+ monotonic counters")]
        ENG["AES / SHA / PKA / TRNG"]
        SB["Secure boot engine"]
        LC["Lifecycle + debug control"]
    end
    CryHW <-- "shared RAM + mailbox / IPC interrupt" --> FW
    CDD <-- "IPC" --> FW
    FW --- KS & ENG & SB & LC
    CryHW -. "SEv (R25-11: secure boot)" .-> IdsM
    CDD -. "status" .-> BswM
```

| Piece | Delivered by | You configure |
|---|---|---|
| HSM firmware | Silicon vendor or security-software vendor | Key slots, secure-boot table, lifecycle (via vendor tools) |
| Crypto driver (HSM) | Same vendor (matching the HSM firmware) | Driver objects, primitives, keys, key elements |
| Csm, CryIf, KeyM, SecOC, IdsM | BSW vendor (Vector, EB, ETAS, …) | Jobs, channels, PDUs, certificates, events |
| CDD for HSM extras | Vendor or you | Secure-boot status, debug unlock, lifecycle |
| Freshness Value Manager | You / OEM specification (SWC or CDD) | Counter scheme, sync messages |

## 1. The crypto stack in detail

### 1.1 Configuration objects and their links

```mermaid
flowchart LR
    subgraph CSM["Csm"]
        J["CsmJob<br/>CsmJobId, priority,<br/>CsmJobPrimitiveRef,<br/>CsmJobKeyRef, CsmJobQueueRef,<br/>CsmProcessingMode (sync/async)"]
        P["CsmPrimitives<br/>e.g. CsmMacGenerate:<br/>AlgorithmFamily = AES,<br/>AlgorithmMode = CMAC,<br/>ResultLength = 16"]
        Q["CsmQueue<br/>CsmChannelRef → CryIfChannel"]
        K["CsmKey<br/>→ CryIfKey"]
    end
    subgraph CRYIF["CryIf"]
        CH["CryIfChannel<br/>→ CryptoDriverObject"]
        CK["CryIfKey<br/>→ CryptoKey"]
    end
    subgraph CRY["Crypto driver"]
        DO["CryptoDriverObject<br/>(e.g. HSM channel 0)<br/>supported CryptoPrimitives"]
        KEY["CryptoKey<br/>→ CryptoKeyType"]
        KT["CryptoKeyType<br/>→ CryptoKeyElements"]
        KE["CryptoKeyElement<br/>id, size, read/write access,<br/>persist, (HSM slot mapping:<br/>vendor-specific)"]
    end
    J --> P
    J --> Q --> CH --> DO
    J --> K --> CK --> KEY --> KT --> KE
```

Rules that matter for security:

- A job refers to a **key by ID**, never to key bytes. With an HSM, the key element is mapped to an **HSM key slot**; the host never sees the value.
- Key element **read access**: set to *denied* for secret keys (`CRYPTO_RA_DENIED` style setting) so `Crypto_KeyElementGet` can't export them.
- Key element **write access**: only via the provisioning path (KeyM / SHE M1–M5 style protocol), or *denied* after production.
- Use **asynchronous** jobs for HSM work (signature verification can take milliseconds); `Csm_<Service>` returns `E_OK` and the result comes in the callback `Csm` → user notification.

### 1.2 One asynchronous job through the stack

```mermaid
sequenceDiagram
    participant U as User (SecOC / Dcm / SWC)
    participant C as Csm
    participant I as CryIf
    participant D as Crypto driver (HSM)
    participant H as HSM firmware
    U->>C: Csm_MacVerify(jobId, SINGLECALL, data, len, mac, macBits, &result)
    C->>C: Queue job by priority (CsmQueue)
    C->>I: CryIf_ProcessJob(channelId, job)
    I->>D: Crypto_ProcessJob(objectId, job)
    D->>D: Copy data + MAC to shared RAM, build request descriptor
    D->>H: Write mailbox, raise IPC interrupt
    D-->>U: E_OK (accepted, async)
    H->>H: Check key slot usage flags (MAC-verify allowed?), compute CMAC, constant-time compare
    H-->>D: IPC interrupt: response (status, verify result)
    D->>I: CryIf_CallbackNotification(job, E_OK)
    I->>C: Csm_CallbackNotification(job, E_OK)
    C->>U: User callback: result = CRYPTO_E_VER_OK / NOT_OK
```

### 1.3 Key provisioning paths

| Path | When | AUTOSAR APIs |
|---|---|---|
| Factory, HSM vendor tool | Initial keys, before AUTOSAR runs | Outside AUTOSAR (debug/production interface) ⛔ once locked |
| SHE-style key update (M1–M5) | Workshop / OEM backend key update | `Csm_KeyElementSet` (M1–M3) + `Csm_KeySetValid`; result M4/M5 via `Csm_KeyElementGet` (vendor-defined element) |
| KeyM crypto-key sub-module | Derive / update keys in the field | `KeyM_Start`, `KeyM_Update`, `KeyM_Finalize` |
| Key wrap / unwrap (R24-11) | Import keys encrypted under a KEK | `Csm_JobKeyWrap`, `Csm_JobKeyUnwrap` |
| Certificates | PKI for 0x29, TLS, signed updates | `KeyM_SetCertificate`, `KeyM_VerifyCertificate(Chain)` |

## 2. SecOC integration

### 2.1 Secured PDU layout

```text
 Authentic PDU (from Com)         | Truncated Freshness Value | Truncated MAC (Authenticator)
 e.g. 8 bytes CAN-FD payload part | e.g. 8 bits (LSBs of FV)  | e.g. 24 / 28 / 32 / 64 bits

 MAC input  = SecOCDataId (16 bit) ‖ Authentic PDU ‖ FULL Freshness Value
 MAC        = CMAC-AES-128(key in HSM, MAC input) → truncated to SecOCAuthInfoTruncLength
```

### 2.2 Configuration you must decide

| Parameter (SWS name) | Meaning | Typical choice / guidance |
|---|---|---|
| `SecOCDataId` | 16-bit ID included in the MAC | Unique per secured PDU (prevents swapping PDUs with the same key) |
| `SecOCFreshnessValueId` | ID passed to the FVM | One per PDU or per counter group |
| `SecOCFreshnessValueLength` | Full FV length (bits) | e.g. 64 (trip counter ‖ reset counter ‖ message counter) |
| `SecOCFreshnessValueTruncLength` | FV bits sent on the bus | 4–8 bits on classic CAN, more on CAN-FD/Ethernet |
| `SecOCAuthInfoTruncLength` | MAC bits sent | ≥ 24 (minimum per common OEM specs; 64+ where bandwidth allows) |
| `SecOCTxAuthServiceConfigRef` / `SecOCRxAuthServiceConfigRef` | Csm job (MacGenerate / MacVerify) | Job with HSM key, async |
| `SecOCAuthenticationBuildAttempts` / `SecOCAuthenticationVerifyAttempts` | Retries when FV is ambiguous | Small number (2–3); each retry tries the next FV candidate |
| `SecOCQueryFreshnessValue` | Freshness via `CFUNC` (callout) or `RTE` (SWC) | CFUNC for performance; RTE if FVM is a SWC |
| `SecOCVerificationStatusPropagationMode` | Report BOTH / FAILURE_ONLY / NONE | BOTH during integration, FAILURE_ONLY in production; feed IdsM |
| `SecOCUseAuthDataFreshness` | Take freshness from part of the authentic PDU (e.g. timestamp) | When freshness is in the payload |
| `SecOCRxAcceptanceWindow` style / FVM window | How far ahead a received counter may be | Defined in FVM: larger = more tolerant, more replay window |
| `SecOCIgnoreVerificationResult` | Pass PDU even if MAC fails | **Only during development**; never in production |

### 2.3 Freshness Value Manager (FVM)

```mermaid
flowchart TB
    subgraph TX["Transmitter"]
        T1["SecOC_GetTxFreshness(FvId)"] --> T2["FV = TripCnt ‖ ResetCnt ‖ MsgCnt++"]
        T2 --> T3["Return full FV,<br/>SecOC sends only LSBs"]
    end
    subgraph RX["Receiver"]
        R1["SecOC_GetRxFreshness(FvId, truncFV, attempts)"] --> R2["Take latest accepted FV,<br/>replace LSBs with truncFV"]
        R2 --> R3{"Result ≤ latest accepted?"}
        R3 -- yes --> R4["Increment upper part (wrap-around)"]
        R3 -- no --> R5["Candidate FV"]
        R4 --> R5
        R5 --> R6{"Within acceptance window?"}
        R6 -- no --> R7["E_NOT_OK → verification fails"]
        R6 -- yes --> R8["MAC verify with candidate FV;<br/>on success store as latest accepted"]
    end
    SYNC["Sync / trip-counter master ECU<br/>broadcasts authenticated TripCnt,<br/>e.g. at ignition"] --> T2
    SYNC --> R2
```

- **Counter persistence:** save `TripCnt`/`ResetCnt` in NvM at shutdown (and periodically); if the counter resets after power loss, replay becomes possible.
- **Never accept** a candidate FV ≤ the last accepted one (replay).
- The FVM is **not** standardised as a BSW module: AUTOSAR defines the SecOC → FVM interface; the scheme itself comes from OEM specifications (e.g. trip/reset/message counter or timestamp schemes).

### 2.4 Receive path with retries

```mermaid
sequenceDiagram
    participant P as PduR
    participant S as SecOC
    participant F as FVM
    participant M as Csm (HSM)
    participant I as IdsM / Dem
    P->>S: SecOC_RxIndication(secured PDU)
    S->>S: Parse authentic part, truncFV, truncMAC
    loop attempt = 0 .. SecOCAuthenticationVerifyAttempts
        S->>F: SecOC_GetRxFreshness(id, truncFV, attempt)
        F-->>S: candidate FV (or E_NOT_OK)
        S->>M: Csm_MacVerify(DataId ‖ PDU ‖ FV, truncMAC)
        M-->>S: VER_OK / VER_NOT_OK
    end
    alt VER_OK
        S->>F: report verified FV (update latest accepted)
        S->>P: PduR_SecOCIfRxIndication(authentic PDU) → Com
    else all attempts failed
        S->>I: verification status FAIL → IdsM SEv, optional Dem event
        S->>S: Drop PDU
    end
```

### 2.5 SecOC integration checklist

- [ ] One key per security domain / ECU group, stored in HSM slots with MAC-generate or MAC-verify usage only
- [ ] `SecOCDataId` unique per PDU; MAC length ≥ OEM minimum
- [ ] FVM: sync message authenticated; counters persisted; acceptance window documented
- [ ] Gateway: re-authentication or pass-through decided per route
- [ ] Startup: what happens before freshness is synchronised (accept nothing? accept with flag?) → BswM rule
- [ ] `SecOCIgnoreVerificationResult = FALSE` in production builds (add a build check)
- [ ] Verification failures → IdsM security events; rate-limited Dem DTC
- [ ] Bus load and latency measured (HSM async MAC time × number of PDUs per cycle)

## 3. Secure boot integration

AUTOSAR does **not** standardise secure boot itself: it is done by the **HSM firmware + boot manager / FBL** before AUTOSAR starts. AUTOSAR integrates the **result** and keeps the **reference values** up to date. R25-11 added **security events for secure boot** in the Crypto driver.

### 3.1 Boot modes you will meet

| Mode | How it works | Pros / cons |
|---|---|---|
| **Sequential (strict)** | HSM verifies the bootloader/app **before** releasing the host core | Strongest; adds startup latency (signature check of large images) |
| **Parallel** | Host starts, HSM verifies in parallel; keys stay locked until the check passes | Fast startup; app runs before verification ends → keys must be gated |
| **Deferred / partial** | Critical part verified at start, the rest later | Compromise for large images |
| **SHE BOOT_MAC style** | CMAC over the bootloader compared with `BOOT_MAC` in SHE | Symmetric, simple; reference MAC must be updated after flashing |

### 3.2 Sequence with AUTOSAR

```mermaid
sequenceDiagram
    participant H as HSM firmware
    participant B as Boot manager / FBL (host)
    participant E as EcuM / BswM (AUTOSAR app)
    participant C as CDD / Crypto driver
    participant N as Csm users (SecOC, Dcm)
    H->>H: Verify own firmware (ROM), then boot table entries:<br/>FBL, application blocks (signature or CMAC vs reference)
    alt sequential mode
        H->>B: Release host core only if FBL valid
    else parallel mode
        H->>B: Release host core immediately, keep checking app
    end
    B->>B: Check application valid flag, jump to app (or stay in FBL)
    B->>E: EcuM_Init → StartOS
    E->>C: Read secure-boot status (CDD API or vendor Crypto driver service)
    C->>H: IPC: get boot status
    H-->>C: PASSED / FAILED / IN_PROGRESS (per block)
    C-->>E: status → BswM mode request port "SecureBootState"
    alt PASSED
        E->>N: BswM: enable SecOC Tx, allow keys, ComM full com
        H->>H: Unlock key slots bound to "boot OK" (key-usage policy)
    else FAILED
        E->>E: BswM: limp-home mode, no SecOC keys (HSM refuses), report SEv + DTC, allow only diagnostic reprogramming
    end
```

### 3.3 What to configure

| Item | Where | Guidance |
|---|---|---|
| Boot table: which memory ranges, which key, which algorithm | HSM firmware config (vendor tool) | Cover FBL **and** application **and** calibration if security-relevant |
| Reaction on failure | HSM config + BswM rules | Key lock (keys bound to boot status), reset, or stay in FBL; never "continue silently" |
| Key-usage policy "boot-protected keys" | HSM key slot attributes | SecOC / 0x29 keys usable only if boot status = PASSED |
| Status read-out | CDD or vendor Crypto-driver extension | Map to BswM mode; report SEv (R25-11 Crypto driver SEv) |
| Reference update after flashing | FBL calls HSM after successful programming (new signature/CMAC) | Part of secure flashing; anti-rollback counter commit |
| Lifecycle | HSM lifecycle (development → production ⛔) | Secure boot enforcement only effective in production lifecycle |

## 4. Secure diagnostics: 0x27 and 0x29

### 4.1 0x27 SecurityAccess with HSM

| Dcm parameter | Guidance |
|---|---|
| `DcmDspSecurityLevel`, `DcmDspSecuritySeedSize`, `DcmDspSecurityKeySize` | Seed ≥ 16 bytes from **HSM TRNG**; key = CMAC/HMAC over seed with an **ECU-individual** key in HSM |
| `DcmDspSecurityNumAttDelay`, `DcmDspSecurityDelayTime`, `DcmDspSecurityDelayTimeOnBoot` | Delay after failures; delay at boot to stop brute force by resetting |
| Attempt counter persistence (`DcmDspSecurityAttemptCounterEnabled` + `GetSecurityAttemptCounter`/`SetSecurityAttemptCounter` callouts) | Store in NvM immediate block |
| `DcmDspSecurityUsePort` (`USE_ASYNCH_FNC_CALL` / `USE_ASYNCH_CLIENT_SERVER`) | Async: callout `GetSeed`/`CompareKey` calls Csm and returns `DCM_E_PENDING` until done |

### 4.2 0x29 Authentication (certificate-based, APCE)

```mermaid
sequenceDiagram
    participant T as Tester
    participant D as Dcm
    participant K as KeyM
    participant C as Csm (HSM)
    T->>D: 0x29 01 verifyCertificateUnidirectional (tester certificate, challenge request)
    D->>K: KeyM_SetCertificate + KeyM_VerifyCertificateChain (OEM root in HSM / NvM)
    K->>C: Csm_SignatureVerify (certificate signature)
    C-->>K: OK
    K-->>D: certificate valid, extract role / rights (DcmDspAuthenticationRoleElement)
    D->>C: Csm_RandomGenerate → server challenge
    D-->>T: 0x69 01 challenge
    T->>D: 0x29 03 proofOfOwnership (signature over challenge)
    D->>C: Csm_SignatureVerify with tester public key from certificate
    C-->>D: VER_OK
    D->>D: Set authentication state + role for this connection
    D-->>T: 0x69 03 ownershipVerified
    Note over D: Services / DIDs / routines checked against role (DcmDspAuthentication… role masks)
```

| Item | Guidance |
|---|---|
| Root certificate | Stored write-protected (HSM or NvM with integrity), referenced by KeyM |
| Role mapping | Certificate extension → Dcm role bits; services require roles (e.g. flashing, coding, debug unlock) |
| Deauthentication | On session timeout / ECU reset / 0x29 00 |
| R23-11 additions | Authentication TransmitCertificate; secure variant coding |
| Security events | Failed authentication → IdsM SEv (R24-11 added Dcm SEv) |

## 5. Secure debug (JTAG / SWD) integration

AUTOSAR has **no standard module for debug control**. Debug ports are controlled by **hardware lifecycle + HSM**. The AUTOSAR stack provides the **authorised request path**: Dcm (0x29 role "debug") → CDD → HSM.

```mermaid
sequenceDiagram
    participant T as Engineer + tester
    participant D as Dcm
    participant X as CDD "DebugCtrl"
    participant H as HSM firmware
    participant B as OEM authorisation server
    T->>D: 0x29 authenticate (role DEBUG required)
    T->>D: 0x31 01 <RID: requestDebugChallenge> (OEM-defined RID)
    D->>X: Routine callout
    X->>H: IPC: get challenge (UID + nonce)
    H-->>X: challenge
    X-->>D: routine result → tester
    T->>B: challenge + justification
    B-->>T: signed debug token (UID, nonce, domains, expiry)
    T->>D: 0x31 01 <RID: submitDebugToken> (token)
    D->>X: callout
    X->>H: IPC: verify token
    H->>H: Verify signature, UID, nonce, lifecycle, LOCK production keys, open requested debug domains until reset
    H-->>X: OK / NOK
    X->>X: Report SEv "debug opened" to IdsM, persist counter in NvM
    X-->>D: result
```

| Item | Guidance |
|---|---|
| Production lifecycle | Debug closed by HSM lifecycle / fuses ⛔ at end of line |
| Pins | `Port` config: JTAG pins as GPIO or disabled in production (defence in depth) |
| Unlock request | Only after 0x29 with debug role; RID numbers are OEM-defined |
| Keys | HSM must block production keys while debug is open |
| Logging | IdsM SEv + NvM counter "debug unlock count" |
| Re-lock | Automatically on reset / timeout |

Generic concept and lifecycle diagrams: [Secure JTAG](../03_Security-Architecture/Security-Concepts/Secure-JTAG.md).

## 6. IdsM integration

```mermaid
flowchart LR
    S1["SecOC verify fail"] --> IdsM
    S2["Dcm auth fail / 0x27 invalid key"] --> IdsM
    S3["CanIf unexpected PDU (R24-11)"] --> IdsM
    S4["Firewall drop (R23-11)"] --> IdsM
    S5["Crypto driver: secure boot fail (R25-11)"] --> IdsM
    S6["KeyM certificate invalid"] --> IdsM
    S7["CDD: debug opened"] --> IdsM
    IdsM --> F["Filter chain: aggregation,<br/>thresholds, rate limits"]
    F --> Q["Qualified SEv (QSEv)<br/>severity (R24-11), storage"]
    Q --> R["Report via PduR to IdsR<br/>(central IDS / backend, VSOC)<br/>R25-11: MAC/signature authenticator"]
    Q --> Dem["Optional Dem DTC"]
```

Configure: security event IDs (OEM catalogue), filters per event, reporting mode (BSW reporting mode API R25-11), context data, **authenticator** for reports (R25-11), NvM storage (R24-11), BswM control of reporting start/stop.

## 7. Secure flashing integration

```mermaid
flowchart LR
    A["Dcm: 0x10 02 in application"] --> B["Callout: set programming-request flag<br/>(NvM / no-init RAM), Mcu_PerformReset"]
    B --> C["FBL (outside AUTOSAR or AUTOSAR-based FBL):<br/>0x29 / 0x27, 0x34/0x36/0x37,<br/>signature verify via HSM"]
    C --> D["HSM: update secure-boot reference,<br/>commit anti-rollback counter"]
    D --> E["Reset → secure boot → AUTOSAR app"]
    E --> F["App: read new SW versions (DIDs),<br/>report to backend / UCM master"]
```

Details: [Secure flashing](../03_Security-Architecture/Secure-Flashing/README.md) and [Anti-rollback storage](../03_Security-Architecture/Secure-Flashing/Anti-Rollback-Storage.md). For A/B updates in the application (FOTA), use **MemAcc** to write the inactive bank and let the HSM verify before switching.

## 8. Integration order (step by step)

| Step | Action | Done when |
|---|---|---|
| 1 | Bring up HSM firmware in **development lifecycle**, flash with vendor tool | HSM answers IPC "get version" |
| 2 | Integrate vendor Crypto driver; configure one driver object and one **test key** | `Csm_RandomGenerate` and an AES-CMAC test vector pass |
| 3 | Add CryIf/Csm jobs for each user (SecOC, Dcm, TLS, KeyM) | All jobs pass known-answer tests (KATs) at startup in debug builds |
| 4 | KeyM: root certificate, certificate slots | Chain verification of a test certificate passes |
| 5 | SecOC on 1–2 PDUs, FVM with counters + NvM | Two ECUs (or CANoe) exchange authenticated PDUs; tamper and replay rejected |
| 6 | Dcm 0x29 (and 0x27 if required) | Role-based access works; failures delayed and counted |
| 7 | Secure boot table in HSM; BswM rule on boot status | Corrupt one byte of the app → boot status FAILED, keys locked, limp-home |
| 8 | IdsM events from all sources | Events visible at IdsR / logged |
| 9 | Secure debug path (CDD + RIDs) | Token-based unlock works only on the target UID |
| 10 | Performance: HSM load, bus latency | Within timing budget |
| 11 | Production keys via secure provisioning ⛔, lifecycle to production ⛔, debug closed ⛔ | EOL test: debugger can't attach, unsigned image doesn't boot |
| 12 | Pen test, fuzzing (UDS, SecOC), fault injection on boot check | Findings closed, evidence for R155 ([mapping](../03_Security-Architecture/Security-Concepts/Regulations-Mapping.md)) |

## 9. Common integration mistakes

| Mistake | Effect | Fix |
|---|---|---|
| Keys as plain arrays in `Crypto_Cfg.c` | Key extraction from flash dump | Keys only in HSM slots; config refers to slot IDs |
| Sync Csm jobs on HSM | Task overruns, watchdog resets | Async jobs + callbacks |
| SecOC freshness not persisted | Replay after reset | NvM write at POST_RUN + periodic |
| `SecOCIgnoreVerificationResult` left TRUE | No protection | Build-time check |
| 0x27 attempt counter in RAM | Brute force with resets | NvM + delay on boot |
| Boot status ignored by BswM | Compromised app still uses keys | Key-usage policy in HSM + BswM gating |
| Det/Dlt print key material | Leak | Never log key material; disable Det in production |
| XCP open in production | Memory read/write | Disable or authenticate |

## References

- AUTOSAR CP R25-11 SWS: Crypto Service Manager, Crypto Interface, Crypto Driver, Key Manager, Secure Onboard Communication, Diagnostic Communication Manager, Intrusion Detection System Manager, BSW Mode Manager, https://www.autosar.org/fileadmin/standards/R25-11/CP/
- AUTOSAR FO R25-11 RS Secure Onboard Communication (moved to Foundation)
- AUTOSAR CP *Explanation of Security Overview* / *Utilization of Crypto Services* (EXP documents)
- In this repo: [HSM concept](../03_Security-Architecture/HSM-Concept/README.md), [SHE](../04_Hardware-Security-Module/SHE/README.md), [HSM hardware deep dive](../04_Hardware-Security-Module/Hardware-Deep-Dive/README.md)
