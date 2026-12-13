# 4. Countermeasures and a safe home-lab plan

[← SoC and hardware attacks](README.md)

> [!WARNING]
> **Heads-up: how this content was made.** Compiled from public research and design guidance **with the help of Claude**. Practise only on boards you own, in the isolated lab. Glitching and debug-lock experiments can **permanently brick** a chip ⛔ (e.g. STM32 RDP level 2 is irreversible).

## Defence in layers

```mermaid
flowchart LR
    L1["Design<br/>threat model includes physical access"] --> L2["Silicon<br/>sensors, shields, redundant logic,<br/>constant-time crypto engines"]
    L2 --> L3["Boot and keys<br/>secure boot, keys in HSM / fuses,<br/>debug locked by lifecycle"]
    L3 --> L4["Software<br/>glitch-resistant checks, masking,<br/>constant-time code"]
    L4 --> L5["System<br/>encrypted memory and storage,<br/>IOMMU, tamper detection"]
    L5 --> L6["Operations<br/>unique keys per device, revocation,<br/>monitoring, updates"]
```

## Countermeasures per attack class

| Attack class | Hardware countermeasures | Software / system countermeasures |
|---|---|---|
| **Debug ports** | Lifecycle fuses, authenticated debug (certificate per device) | Disable UART shells; no secrets in logs |
| **External flash / buses** | Keys only on-chip; inline encryption engines | Encrypt + authenticate firmware and data; verify after copying into internal RAM |
| **DRAM interposers / cold boot** | Memory encryption **with integrity and replay protection**; on-package memory | Keep the most sensitive keys in SRAM/HSM; clear memory on reset |
| **DMA** | IOMMU / SMMU on from early boot | Pre-boot DMA protection; disable unused ports |
| **Timing** | Constant-time crypto engines | Constant-time code; no secret-dependent branches, lookups or early-exit compares |
| **Power / EM side channels** | Masked or dual-rail logic, noise generators, random clock jitter | Masking (split secrets into random shares), shuffling, limit operations per key, key rotation |
| **Voltage / clock / EM / laser faults** | Glitch and light detectors, clock monitors, lockstep cores, parity/ECC, internal regulators | **Redundant checks**, non-trivial success constants (`0x5AA5…` instead of `1`), verify twice, random delays, control-flow integrity counters, check after use, fail to a safe state |
| **Software-induced faults** | ECC DRAM, target row refresh | Lock DVFS/voltage interfaces from untrusted software; disable undervolting |
| **Microarchitectural** | Partitioned caches, speculation barriers, newer silicon | Microcode updates, KPTI, constant-time code, flush on domain switch |
| **Invasive** | Active shields, encrypted buses, distributed key storage, PUFs | Assume any one device can be broken: **unique keys per device**, no fleet-wide secrets |
| **Boot ROM bugs** | Tiny, formally reviewed ROM; fuse-revocable features | Plan revocation (disable ROM features with fuses), new silicon revisions |
| **Supply chain** | Device attestation, authenticated parts | Trusted suppliers, inspection, SBOM / HBOM |

## Writing glitch-resistant code (example)

```c
/* Weak: a single glitch on the branch boots unsigned code */
if (verify_signature(img) == 1) { boot(img); }

/* Stronger */
#define SIG_OK   0x5AA5C33Cu            /* non-trivial value, not 0/1 */
volatile uint32_t r1 = verify_signature_ct(img);
random_delay();                          /* desynchronise the attacker's trigger */
volatile uint32_t r2 = verify_signature_ct(img);
if ((r1 == SIG_OK) && (r2 == SIG_OK) && (r1 == r2)) {
    random_delay();
    if (r1 != SIG_OK) { fault_detected(); }   /* check again after the branch */
    boot(img);
} else {
    fail_secure();                       /* lock keys, stay in recovery */
}
```

This pairs with rule SC-ERR-04 in the [secure coding guidelines](../10_Coding-Rules/Secure-Coding-Guidelines.md).

## Design checklist for an SoC / ECU

| # | Question | Good answer |
|---|---|---|
| 1 | Is physical attack in the threat model? | Yes for vehicles; decided per asset in the TARA |
| 2 | Is there one fleet-wide secret? | No: per-device keys, derived in the HSM |
| 3 | Can debug be opened in the field? | Only with a signed, per-device unlock; logged |
| 4 | Does secure boot have a single comparison? | No: redundant checks + hardware glitch detection |
| 5 | Are keys ever on an external bus or in DRAM? | No (or encrypted with integrity) |
| 6 | Is crypto constant time and masked where needed? | Yes, certified engines where possible |
| 7 | Is the IOMMU on before any DMA-capable device is enabled? | Yes |
| 8 | Can untrusted software change voltage/clock? | No |
| 9 | Is there a plan if the boot ROM is broken? | Revocation fuses, silicon respin, fleet monitoring |
| 10 | Has a lab tested it (side channel + FI)? | Yes, e.g. evaluation to SESIP / CC AVA_VAN level as needed |

## Safe home-lab exercises

| # | Exercise | Hardware | Risk |
|---|---|---|---|
| 1 | Find and use UART on your Raspberry Pi; read boot logs | Pi 4 | None |
| 2 | Dump an SPI flash of an old router or spare board | CH341A programmer | Low |
| 3 | Timing attack on a naive password compare you write yourself | Any MCU / PC | None |
| 4 | Power analysis with ChipWhisperer-Lite on its own target board | ChipWhisperer | None |
| 5 | Voltage glitch a loop/password check you wrote, on a **spare** STM32 (not the U585 Discovery you use daily) | ChipWhisperer or PicoEMP + spare STM32 | Medium: can brick ⛔ |
| 6 | Implement redundant checks and masking, repeat 3–5, compare success rates | Same | Low |
| 7 | Flush+Reload cache timing demo on your own PC | PC | None |

> ⚠ Never set STM32 RDP Level 2 or blow fuses on a board you still need. Never attack ECUs or vehicles you don't own.

## Related

- [Attack types](01-Attack-Types.md) · [Real-world attacks](02-Real-World-Attacks.md) · [Papers and study path](03-Papers-and-Study.md)
- [Hardware deep dive (HSM/TEE)](../04_Hardware-Security-Module/Hardware-Deep-Dive/README.md) · [STM32 Discovery lab](../01_Home-Lab/07-STM32-Discovery.md)
