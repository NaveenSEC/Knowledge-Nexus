# 04 · Memory stack: NvM, MemIf, Fee, Ea, MemAcc, Mem (and the old Fls/Eep)

[← Communication stack](03-Communication-Stack.md) · Next: [MCAL and I/O](05-MCAL-and-IO.md)

> [!WARNING]
> **Heads-up: how this content was made.** Paraphrased from public AUTOSAR SWS documents (NvM, MemIf, Fee, Ea, MemAcc, Mem) and release overviews **with the help of Claude** (Anthropic's AI assistant), 15 Dec 2026.

## 1. Old vs new stack

```mermaid
flowchart TB
    subgraph LEGACY["Legacy (up to R24-11 drivers)"]
        NvM1["NvM"] --> MemIf1["MemIf"] --> Fee1["Fee"] --> Fls1["Fls (obsolete R24-11, removed R25-11)"]
        MemIf1 --> Ea1["Ea"] --> Eep1["Eep (obsolete R24-11, removed R25-11)"]
    end
    subgraph NEWS["Reworked (since R21-11)"]
        NvM2["NvM / BndM"] --> MemIf2["MemIf"] --> Fee2["Fee / Ea"] --> MemAcc["MemAcc<br/>address areas, sub-areas,<br/>job arbitration"]
        Upd["Update / FOTA user<br/>(CDD, Dcm routine)"] --> MemAcc
        MemAcc --> Mem1["Mem: internal code flash"]
        MemAcc --> Mem2["Mem: data flash"]
        MemAcc --> Mem3["Mem: external QSPI flash"]
    end
```

## 2. Modules

| Module | Role | Key configuration | Security notes |
|---|---|---|---|
| **NvM** | Block management: RAM mirror ↔ NV, `ReadAll`/`WriteAll`, redundancy, CRC | Blocks (native/redundant/dataset), CRC type, write protection, immediate vs deferred | CRC detects corruption, **not tampering**: store keys in the HSM, not in NvM; protect integrity of security data with a MAC if needed; write-once blocks for VIN / certificates |
| **BndM** | Bulk NV data | Block sets | – |
| **MemIf** | Selects Fee/Ea device | Device indices | – |
| **Fee** | EEPROM emulation in data flash: virtual blocks, sectors, garbage collection | Block sizes, number of writes, sector switch | Power-loss safe design; immediate data blocks for crash/security data |
| **Ea** | Uniform EEPROM access | Block config | – |
| **MemAcc** | Address-based access over all memories; areas and sub-areas; job priority | Address areas mapped to Mem instances | Designed for OTA (A/B partitions) |
| **Mem** | One driver per memory device | Sectors, erase/write units, ECC handling | Code flash write access only where intended; protect HSM-owned areas |
| **Fls / Eep** | Classic drivers | – | Obsolete since R24-11, removed in R25-11 |
| **RamTst / FlsTst** | RAM test / flash signature test | Algorithms, test blocks | FlsTst CRC ≠ secure boot (no key) |

## 3. Where security data lives

| Data | Recommended place | Why |
|---|---|---|
| Secret / private keys | **HSM-private NVM** (never in host NvM) | Host compromise must not reveal keys |
| Certificates (public) | NvM block (write-protected) or HSM, managed by KeyM (R25-11: optional NvM interface) | Public, but integrity matters (verify chain at use) |
| SecOC freshness counters | NvM (written at shutdown and periodically) or HSM monotonic counter | Must not go backwards after reset |
| 0x27 attempt counter / delay timer | NvM immediate block | Survive reset (brute force) |
| Anti-rollback counter | HSM monotonic counter / OTP | [Anti-rollback storage](../03_Security-Architecture/Secure-Flashing/Anti-Rollback-Storage.md) |
| IdsM stored events | NvM (R24-11 event storage) | Evidence for R155 monitoring |

## References

- AUTOSAR CP R25-11 SWS NVRAM Manager, Memory Access, Memory Driver, Flash EEPROM Emulation, https://www.autosar.org/fileadmin/standards/R25-11/CP/
- AUTOSAR CP R21-11 Release Overview (memory stack rework)
