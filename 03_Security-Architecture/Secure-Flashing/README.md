# Secure flashing: end to end, at bootloader level

[← Security Architecture](../README.md) · Deep dives: [Anti-rollback storage](Anti-Rollback-Storage.md) · [Learnings from OEMs and Tier-1s](OEM-Tier1-Learnings.md)

> [!WARNING]
> **Heads-up: how this content was made.** Written from **public sources** (ISO 14229 service and NRC definitions as publicly documented, NXP/Arm/TF-A/TF-M/MCUboot/Android open documentation, published research and OEM service bulletins) **with the help of Claude** (Anthropic's AI assistant), 14 Dec 2026. It describes **common industry patterns**, not any one OEM's confidential flashing specification. Routine IDs and DIDs other than the ISO-defined ones differ per OEM: check your OEM spec. Keep NDA material (OEM specs, key formats, seed/key algorithms) out of this public repository.

**Secure flashing** = only the right software, from the right source, in the right version, can be written into an ECU, and the ECU will only run it after verifying it. It joins four things:

1. **Who may flash** (tester / workshop / backend authentication: UDS 0x27 or 0x29, gateway unlock)
2. **What may be flashed** (signature over the image and its metadata, verified in the ECU, ideally by the HSM)
3. **Which version** (anti-rollback: security version must not go down → [storage deep dive](Anti-Rollback-Storage.md))
4. **Safe process** (power loss, interrupted transfer, dependencies, never a bricked or half-valid ECU)

## 1. End-to-end architecture

```mermaid
flowchart LR
    subgraph BACK["OEM backend"]
        direction TB
        BLD["Build server<br/>(binary, SBOM, version, SVN)"] --> SIGN["Signing service<br/>(key in backend HSM)"]
        SIGN --> PKG["Flash container<br/>(ODX/PDX, logical blocks,<br/>signature, metadata)"]
        AUTHS["Authorisation server<br/>(tester certificates, unlock tokens)"]
    end
    subgraph WS["Workshop / factory / OTA master"]
        TST["Tester (ODIS, wiTECH, GDS2/SPS2, …)<br/>or OTA update master in the vehicle"]
    end
    subgraph CAR["Vehicle"]
        GW["Central / secure gateway<br/>(diagnostic firewall, unlock state)"]
        subgraph ECU["Target ECU"]
            direction TB
            FBL["Flash bootloader (FBL)<br/>UDS stack, flash driver, state machine"]
            HSM["HSM / secure core<br/>keys, SHA, signature verify,<br/>monotonic counters"]
            NVM["Flash: FBL | App A (| App B) | data / counters"]
            FBL <--> HSM
            FBL <--> NVM
        end
    end
    PKG --> TST
    AUTHS <-- "online token / certificate" --> TST
    TST -- "DoIP / CAN-FD (UDS)" --> GW
    GW -- "routed after authorisation" --> FBL
```

| Layer | Protects against | Typical mechanism |
|---|---|---|
| Backend signing | Fake or modified software | Private key only in backend HSM; two-person approval for release keys |
| Tester / user authentication | Unauthorised tools and people | Online token (VW SFD), AutoAuth + Secure Gateway (Stellantis), certificate-based UDS 0x29 |
| Gateway | Direct access to internal buses | Diagnostic firewall: write/flash routed only after authorisation |
| ECU authentication of the tester | Tester impersonation | UDS 0x29 (certificate, challenge-response) or legacy 0x27 seed/key |
| ECU verification of the image | Malicious image even from an authorised tester | Signature over image + metadata, verified in the ECU (HSM) before marking valid |
| Anti-rollback | Downgrade to a vulnerable but genuinely signed version | Security version number (SVN) compared with a monotonic counter |
| Secure boot (every start) | Changes made outside the flashing process (e.g. direct flash write) | Boot-time verification ([Secure Boot](../Security-Concepts/Secure-Boot.md)) |
| Post-flash binding | Swapped or foreign ECUs | Vehicle binding / configuration handshake (e.g. GM SDAC, VW component protection) |

## 2. The UDS flashing sequence in detail

ISO 14229-1 defines the services and NRCs; the **routine IDs (RID) and DIDs marked "typical"** come from widely used HIS-style flashing specifications and vary per OEM.

```mermaid
sequenceDiagram
    participant T as Tester
    participant A as ECU application
    participant B as ECU flash bootloader (FBL)
    participant H as HSM
    Note over T,A: Phase 1: pre-programming (application running)
    T->>A: 0x10 03 extendedDiagnosticSession
    T->>A: 0x22 F180/F181/F184… read boot SW ID, app SW ID, fingerprint
    T->>A: 0x31 01 <checkProgrammingPreconditions> (typical RID 0x0203): speed=0, voltage ok, engine off
    T->>A: 0x85 02 controlDTCSetting OFF (functional)
    T->>A: 0x28 03 01 communicationControl: disable normal Rx/Tx (functional)
    T->>A: 0x10 02 programmingSession
    A->>A: Set "programming request" flag (noinit RAM / NVM), reset
    A-->>B: Reset → FBL starts, sees the flag, stays in FBL
    B-->>T: 0x50 02 (response sent by the FBL)
    Note over T,B: Phase 2: authentication
    T->>B: 0x29 (certificate + challenge-response, proof of ownership) or 0x27 01/02 seed/key
    B->>H: Verify certificate chain / signature, check role = "flash"
    H-->>B: OK → security state unlocked (session-bound)
    Note over T,B: Phase 3: per logical block
    T->>B: 0x2E <fingerprint DID> write tester ID / date (stored before erase)
    T->>B: 0x34 RequestDownload (format id, address, size)
    B->>B: Check address range, size, SVN in header (header-first) BEFORE erasing
    T->>B: 0x31 01 FF00 eraseMemory (ISO RID) for the block
    B->>B: Invalidate block: clear validity flag FIRST, then erase
    B-->>T: 0x7F 31 78 responsePending (… repeated) then 0x71 01 FF00
    loop 0x36 TransferData, blockSequenceCounter 01,02,…,FF,00,01…
        T->>B: 0x36 <bsc> <data>
        B->>B: (decrypt/decompress if format id says so) write to flash
        B->>H: Update streaming hash
    end
    T->>B: 0x37 RequestTransferExit
    T->>B: 0x31 01 <checkMemory / verify signature> (typical RID 0x0202) + signature
    B->>H: Re-hash the block FROM FLASH, verify signature over (hash ‖ metadata)
    H-->>B: Valid
    B->>B: Write validity flag / presence pattern for this block
    Note over T,B: Phase 4: finish
    T->>B: 0x31 01 FF01 checkProgrammingDependencies (ISO RID): all blocks valid, versions compatible
    B->>H: Commit anti-rollback counter (if policy says "on successful programming")
    T->>B: 0x11 01 ECUReset (hard reset)
    B->>B: Secure boot: verify app → jump
    T->>A: 0x10 03, 0x28 00 01 / 0x85 01 re-enable, 0x14 FF FF FF clear DTCs, 0x22 read new versions
```

### Services, parameters and what the FBL must check

| Service | Request fields | FBL checks (security-relevant) | Typical NRCs |
|---|---|---|---|
| **0x10 02** programmingSession | – | Preconditions (speed, voltage); only from extended session; jump to FBL via reset | 0x22 conditionsNotCorrect, 0x7E subFunctionNotSupportedInActiveSession |
| **0x27** SecurityAccess (legacy) | requestSeed (odd), sendKey (even) | Random seed (TRNG), attempt counter persisted across resets, delay timer after failures | 0x35 invalidKey, 0x36 exceededNumberOfAttempts, 0x37 requiredTimeDelayNotExpired, 0x24 requestSequenceError |
| **0x29** Authentication | Certificate, challenge, proof of ownership | Certificate chain to the OEM root, role/permissions in certificate, validity, revocation, nonce freshness | 0x7F with authentication-specific return values; 0x33 securityAccessDenied on later services |
| **0x2E** fingerprint | DID (OEM-specific) | Write only when unlocked; store before erase (traceability) | 0x33, 0x31 requestOutOfRange |
| **0x31 01 FF00** eraseMemory | Address/length or logical block ID | Address inside an allowed, unlocked block; never the FBL itself; invalidate before erase | 0x31, 0x22, 0x72 generalProgrammingFailure, 0x78 responsePending |
| **0x34** RequestDownload | dataFormatIdentifier (compression/encryption), addressAndLengthFormatIdentifier, memoryAddress, memorySize | Range check; format allowed; header-first SVN/HW-ID check; respond with maxNumberOfBlockLength | 0x70 uploadDownloadNotAccepted, 0x31, 0x33 |
| **0x36** TransferData | blockSequenceCounter + data | Counter must be expected value (wrap FF→00); total size ≤ requested; repeat of last block allowed | 0x73 wrongBlockSequenceCounter, 0x71 transferDataSuspended, 0x72, 0x24 |
| **0x37** RequestTransferExit | (optional CRC) | All bytes received | 0x24, 0x72 |
| **0x31 checkMemory / verify** | Signature (or reference to it) | Hash recomputed **from flash**; signature over hash + metadata; constant-time compare; only then set valid flag | 0x72, 0x22 |
| **0x31 01 FF01** checkProgrammingDependencies | – | All mandatory blocks valid; compatibility matrix (HW/SW, bootloader/app); SVN rules | 0x22 |
| **0x11** ECUReset | hardReset | Secure boot verifies again on every start | – |

## 3. Inside the flash bootloader (FBL)

```mermaid
flowchart TB
    subgraph MAP["Typical flash map (MCU with internal flash)"]
        direction LR
        BM["Boot manager / ROM<br/>(immutable or HSM-verified)"]
        FBLB["FBL<br/>(write-protected, own signature)"]
        APPA["Application A<br/>header: SVN, version, HW ID, length<br/>signature / MAC"]
        APPB["Application B (A/B devices)<br/>or download buffer"]
        DATA["Data flash / EEPROM emulation<br/>validity flags, fingerprints,<br/>attempt counter, anti-rollback copy"]
        HSMF["HSM-only flash<br/>keys, reference MACs,<br/>monotonic counters"]
    end
```

```mermaid
stateDiagram-v2
    [*] --> Reset
    Reset --> CheckFlags: FBL / boot manager starts
    CheckFlags --> Programming: programming-request flag set
    CheckFlags --> VerifyApp: no request
    VerifyApp --> RunApp: app valid flag + secure boot OK + SVN ≥ counter
    VerifyApp --> Programming: invalid / missing / rollback detected (stay in FBL, wait for tester)
    Programming --> Unlocked: 0x27 / 0x29 OK
    Unlocked --> Erasing: header-first checks pass (range, HW ID, SVN)
    Erasing --> Downloading: block invalidated + erased
    Downloading --> Verifying: 0x37
    Verifying --> BlockValid: signature OK (re-hashed from flash)
    Verifying --> Unlocked: signature FAIL (block stays invalid)
    BlockValid --> Unlocked: next block
    BlockValid --> Committing: dependencies OK
    Committing --> Reset: counter update (policy), reset
    RunApp --> [*]
```

### Design rules that make flashing secure (and robust)

| # | Rule | Why |
|---|---|---|
| 1 | **Invalidate before erase**: clear the validity flag first, erase second, write the flag last after verification | Power loss at any point leaves the block *invalid*, never "valid but corrupt" |
| 2 | **Header-first**: receive and check the image header (HW ID, SVN, target address, length) **before erasing** the old software | A rollback or wrong-ECU attempt must not destroy the working application |
| 3 | **Verify what is stored, not what was received**: re-hash from flash after programming | Defeats TOCTOU tricks (data changed between receive and write) |
| 4 | **Sign metadata too**: address, length, HW ID, SVN, block ID are inside the signed data | Prevents mixing a valid signature with a different address or version |
| 5 | **Keys in the HSM**, verification by the HSM; FBL only receives OK/NOK | FBL bugs can't leak keys |
| 6 | **Glitch-resistant decisions**: double-check the result, non-trivial "valid" patterns, random delays | Fault injection on "signature OK" is a known attack ([real-world attacks](../../18_SoC-Hardware-Attacks/02-Real-World-Attacks.md#automotive-and-transport)) |
| 7 | **Attempt counter persisted** in NVM for 0x27/0x29 failures, with increasing delay | Brute force across resets |
| 8 | **FBL can't erase itself** through normal services; FBL update uses a separate, signed "updater" and a fallback | A broken FBL bricks the ECU |
| 9 | **No debug backdoors** in the FBL (hidden services, fixed keys) | Common finding in ECU research |
| 10 | **Anti-rollback commit only after success** (verified + booted, depending on policy) | Avoid locking the ECU out of the only working image |
| 11 | **Rate-limit and time-limit** the programming session (S3 timeout) | Limits abuse windows |
| 12 | **Log** programming events (fingerprint DIDs, security events to IdsM) | Traceability, R155 monitoring |

## 4. Signature formats you will meet

| Format | Signed data | Where used |
|---|---|---|
| Raw signature per logical block | SHA-256 of block ‖ metadata, ECDSA P-256 / RSA-2048/3072 | Classic MCU FBLs |
| CMAC per block (symmetric) | AES-128-CMAC with a key in HSM/SHE | Cost-sensitive ECUs (SHE: BOOT_MAC for boot, not for authenticity across ECUs) |
| Certificate chain + signed manifest | Manifest lists block hashes, SVN, HW IDs | Modern HPCs, OTA (Uptane-style) |
| Android vbmeta / AVB | Hash/hashtree descriptors, rollback index | Android IVI |
| X.509-wrapped images | Certificate carries hash + version | TI Jacinto, Qualcomm (hash table segment) |
| MCUboot TLV trailer | Hash, signature, security counter (protected TLV) | MCUs with MCUboot / TF-M |

## 5. Checklist for a secure-flashing review

- [ ] Who can enter programming session? Preconditions enforced in the **ECU**, not only the tester
- [ ] 0x29 with certificates (or 0x27 only with per-ECU keys, TRNG seed, persisted attempt counter)
- [ ] Image signature verified **inside the ECU** over data **and** metadata, re-hashed from flash
- [ ] Header-first checks before erase; invalidate-before-erase; valid flag written last
- [ ] SVN compared with a **monotonic counter** in protected NVM; commit policy defined ([details](Anti-Rollback-Storage.md))
- [ ] FBL write-protected and itself verified by secure boot
- [ ] Power-loss tests at every step (cut power during erase, mid-transfer, during flag write, during counter update)
- [ ] Fault-injection resistance of "signature OK" and "SVN ≥ counter" decisions
- [ ] Gateway/diagnostic firewall rules for programming services
- [ ] Event logging and fingerprints for every programming attempt

## References

- ISO 14229-1 (UDS) service and NRC definitions; ISO 13400 (DoIP)
- [Diagnostic sessions: 0x27 vs 0x29 in this repo](../Diagnostic-Sessions/README.md)
- Weimerskirch, *Secure Software Flashing*, SAE Int. J. Passeng. Cars 2009-01-0272
- Pozzobon et al., *Fuzzy Fault Injection Attacks Against Secure Automotive Bootloaders*, escar Europe 2023
- Uptane standard: https://uptane.org · [OTA in this repo](../../17_Automotive-IVI-Unit/02-OTA.md)
