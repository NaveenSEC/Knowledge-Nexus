# Qualcomm at hardware level: TrustZone, QTEE and secure processors (SA8155P, SA8255P, SA8775P Ride Flex)

[← Hardware deep dive](README.md)

> [!WARNING]
> **Heads-up: how this content was made.** Written from **public sources** (Arm architecture documentation, Qualcomm Linux / Dragonwing public docs, Qualcomm certification entries, board-vendor datasheets for the Ride SX 4.0 kit) **with the help of Claude** (Anthropic's AI assistant). Qualcomm automotive documentation is under NDA: this page stays at the level of public information and contains **no fuse maps, register names or internal block names**. Keep your project notes private.

## 0. Which chips

| Chip | Role | Public facts used here |
|---|---|---|
| **SA8155P** | Snapdragon cockpit, 3rd generation | Cockpit SoC (IVI + cluster), typically with a hypervisor running QNX + Android |
| **SA8255P** | Snapdragon cockpit, 4th generation | Kryo Gen-6 CPU (Armv8.2), Adreno 663 GPU, Hexagon tensor processor; SEooC targeting **ASIL B** use cases (board-vendor datasheet) |
| **SA8775P = Snapdragon Ride Flex** | Cockpit **and** ADAS on one chip | Same major blocks as SA8255P; called the "Flex SoC"; SEooC targeting **ASIL D** use cases; mixed-criticality design (Qualcomm, board vendors) |

(If you meant other numbers by "8175" and "8225": Qualcomm's automotive parts in this range are the SA8155P and SA8255P.)

## 1. Arm TrustZone in hardware: two worlds on the same cores

```mermaid
flowchart TB
    subgraph NW["Normal world (NS = 1)"]
        direction TB
        EL0N["EL0: Android apps, Linux user space"]
        EL1N["EL1: guest kernels (Android, Linux, QNX)"]
        EL2["EL2: hypervisor<br/>(stage-2 translation, VM isolation)"]
        EL0N --> EL1N --> EL2
    end
    subgraph SW["Secure world (NS = 0)"]
        direction TB
        SEL0["S-EL0: trusted apps (TAs)<br/>keymaster, DRM, attestation, OEM TAs"]
        SEL1["S-EL1: QTEE secure OS"]
        SEL0 --> SEL1
    end
    EL3["EL3: secure monitor<br/>(switches worlds on SMC, owns secure state)"]
    EL2 -- "SMC instruction" --> EL3
    EL1N -- "SMC" --> EL3
    EL3 <--> SEL1
    subgraph HWC["Hardware that enforces the split"]
        direction LR
        NS["NS bit on every bus transaction"]
        AC["Memory / register access controllers<br/>('register and bus access manager')"]
        SMMU["SMMU: DMA from GPU, DSP,<br/>display, PCIe checked per stream"]
        GIC["Interrupt controller:<br/>secure vs non-secure interrupts"]
    end
    NW -.- HWC
    SW -.- HWC
```

| Mechanism | What the hardware does |
|---|---|
| **NS bit** | Every memory access carries a secure / non-secure attribute. Secure memory rejects non-secure accesses |
| **Exception levels** | EL0 apps → EL1 OS → EL2 hypervisor → EL3 monitor; secure world has S-EL0/S-EL1 |
| **Secure monitor call (SMC)** | The only way from normal to secure world: CPU traps to EL3, which saves the normal state and enters QTEE |
| **Access controllers** | Per-region / per-peripheral permission checks (which master, which world, which VM) |
| **SMMU** | Stops a DMA-capable device (GPU, DSP, PCIe) from reading another VM's or the secure world's memory |
| **Secure interrupts** | Interrupts owned by the secure world can't be masked or redirected by the rich OS |

**Key difference to an MCU HSM:** there is **no separate security CPU** for TrustZone: the same Kryo cores time-share between worlds. Isolation is logical (state + access control), not physical.

## 2. Security blocks in a Snapdragon automotive SoC (generic, public level)

```mermaid
flowchart LR
    subgraph SOC["Snapdragon automotive SoC (SA8155P / SA8255P / SA8775P class)"]
        direction TB
        subgraph BOOT["Boot and identity"]
            PBL["PBL in mask ROM"]
            QF["QFPROM fuses:<br/>secure-boot enable, OEM root-cert hash,<br/>anti-rollback, debug disable, OEM / product ID"]
            HUK["Hardware-unique keys<br/>(derived inside, never exported)"]
        end
        subgraph CPUX["Application CPU cluster (Kryo)"]
            NWX["Normal world: hypervisor + VMs"]
            SWX["Secure world: QTEE + TAs"]
        end
        subgraph CRYX["Crypto hardware"]
            CE["Crypto engine (AES, SHA, HMAC),<br/>used by QTEE and kernel driver"]
            ICE["Inline crypto engine (ICE)<br/>encrypts UFS storage on the fly"]
            RNG["Hardware random number generator"]
        end
        subgraph SUBS["Subsystems with own firmware"]
            DSP["Hexagon DSP / NPU"]
            GPU["Adreno GPU"]
            SAF["Safety / real-time cores<br/>(mixed-criticality parts)"]
        end
        ACX["Access control + SMMU"]
        PBL --> QF
        QF --> SWX
        HUK --> CE
        SWX --> CE
        NWX --> ICE
        SUBS --- ACX
        CPUX --- ACX
    end
```

| Block | Role |
|---|---|
| **PBL + QFPROM** | Root of trust: immutable first code + fused OEM root-certificate hash ([secure boot](../../03_Security-Architecture/Qualcomm-SA8255-Secure-Boot/)) |
| **Hardware-unique key / key derivation** | Keys bound to the chip, used to seal data for this device only |
| **Crypto engine** | Hardware AES/SHA/HMAC; reachable from QTEE and, for non-secret workloads, from the Linux kernel crypto driver |
| **Inline crypto engine (ICE)** | Encrypts/decrypts storage traffic in the UFS path without CPU copies; keys programmed from the secure side |
| **Hardware RNG** | Seeds keys and nonces |
| **Debug policy** | Debug-disable fuses + OEM-signed debug policy ([secure JTAG](../../03_Security-Architecture/Qualcomm-SA8255-Secure-JTAG/)) |
| **Subsystem firmware** | DSP, GPU, audio, safety cores each load signed firmware, verified in the boot chain |

### Secure Processing Unit (SPU), a separate secure element

Some Snapdragon chips also contain an **SPU**: an isolated hardware security core whose function is similar to discrete smartcard secure ICs, with its own CPU, memory, crypto and anti-replay. Public certification entries exist for **mobile** Snapdragon parts (e.g. 855, 865, 888, 8 Gen 1). **Public documents do not say whether SA8155P, SA8255P or SA8775P include an SPU**: check your NDA documentation; don't assume it.

## 3. What happens when Android asks for a key operation

```mermaid
sequenceDiagram
    participant APP as Android app
    participant KS as Android Keystore (normal world)
    participant HV as Hypervisor (EL2)
    participant MON as Secure monitor (EL3)
    participant QTEE as QTEE (S-EL1)
    participant TA as Keymaster TA (S-EL0)
    participant CE as Crypto engine
    APP->>KS: Sign this with key "car_login"
    KS->>HV: SMC (forwarded / filtered by hypervisor for the VM)
    HV->>MON: SMC
    MON->>QTEE: World switch: save normal state, enter secure world
    QTEE->>TA: Dispatch request
    TA->>TA: Unwrap key blob with hardware-derived key (only inside TEE)
    TA->>CE: Use key in crypto engine
    CE-->>TA: Signature
    TA-->>QTEE: Result
    QTEE-->>MON: Return
    MON-->>KS: World switch back with result only
    KS-->>APP: Signature (key never left the secure world)
```

## 4. How SA8155P, SA8255P and SA8775P (Ride Flex) differ

| Aspect | SA8155P | SA8255P | SA8775P (Ride Flex) |
|---|---|---|---|
| Purpose | Cockpit (IVI + cluster) | Cockpit, next generation | **Cockpit + ADAS + driver monitoring on one chip** |
| Safety target (public) | Not stated publicly here | **ASIL B** use cases (SEooC) | **ASIL D** use cases (SEooC) |
| CPU / accelerators | Earlier Kryo generation | Kryo Gen-6 (Armv8.2), Adreno 663, Hexagon tensor processor | Same major blocks as SA8255P |
| TEE | QTEE in TrustZone | QTEE in TrustZone | QTEE in TrustZone |
| Virtualisation | Hypervisor with QNX + Android | Hypervisor with more VMs | Hypervisor separating **mixed-criticality** domains (ASIL D ADAS vs QM infotainment) |
| Extra isolation need | Cluster vs IVI | Cluster vs IVI | **Freedom from interference**: memory bandwidth, caches, interrupts, timing, not only access rights |
| Secure boot | Fused root-cert hash → PBL → XBL → … | Same | Same (public IoT twin adds UEFI Secure Boot) |

**In short:** all three use the **same Qualcomm security architecture** (fused root of trust, TrustZone + QTEE, crypto engines, SMMU, debug policy). Newer parts have more compute and more security engines, and **SA8775P (Ride Flex)** is designed so that **ASIL-D driver-assistance workloads and non-safety cockpit workloads** can share one chip: hardware partitioning and the hypervisor must guarantee both security isolation and safety isolation.

## 5. Mixed criticality on Ride Flex (why isolation gets harder)

```mermaid
flowchart TB
    subgraph CHIP["SA8775P (Ride Flex)"]
        direction LR
        subgraph SAFE["ASIL-B/D domain"]
            ADAS["ADAS perception / planning VM"]
            CLU["Cluster + telltales"]
        end
        subgraph QM["QM domain"]
            IVI["Android infotainment VM"]
            APPS["Apps, voice, media"]
        end
        subgraph SEC["Secure world"]
            QT["QTEE + TAs"]
        end
        HYP["Hypervisor: CPU, memory, interrupt and<br/>bandwidth partitioning"]
        SAFE --- HYP
        QM --- HYP
        HYP --- SEC
    end
    style SAFE fill:#d4edda,stroke:#2a7
    style QM fill:#f8d7da,stroke:#c00
```

| Interference path | Mitigation (typical) |
|---|---|
| Memory access (one VM reads another's RAM) | Stage-2 tables + SMMU + access controllers |
| Memory **bandwidth** / cache thrashing by the QM VM | QoS / bandwidth regulation, cache partitioning |
| CPU time | Dedicated cores or fixed scheduling budgets for the safety VM |
| Shared GPU / NPU | Priority, preemption, per-VM contexts |
| Interrupt storms | Interrupt routing per VM, rate limits |
| Faults in the QM VM | Safety monitoring, watchdog from a safety MCU |

## Related

- [Generic deep dive and comparison with RH850](README.md#5-comparison-how-each-chip-does-it) · [RH850 ICU-S / ICU-M](RH850-ICU-Hardware.md)
- [QTEE](../QTEE/) · [TEE](../TEE/) · [OP-TEE](../OP-TEE/)
- Secure boot per chip: [SA8155P](../../03_Security-Architecture/Qualcomm-SA8155P-Secure-Boot/) · [SA8255](../../03_Security-Architecture/Qualcomm-SA8255-Secure-Boot/) · [SA8775P](../../03_Security-Architecture/Qualcomm-SA8775P-Secure-Boot/)
- [IVI unit architecture](../../17_Automotive-IVI-Unit/01-Architecture.md)

## References

- Qualcomm, Snapdragon Ride (Ride Flex mixed criticality): https://www.qualcomm.com/automotive/solutions/snapdragon-ride
- Thundercomm, SA8255P and SA8775P Ride SX 4.0 (blocks, "Flex SoC", ASIL targets): https://thundercomm.com/product/sa8255p-sa8775p-automotive-development-platform
- Qualcomm Dragonwing / Qualcomm Linux security features: https://dragonwingdocs.qualcomm.com/System/Security/security-features
- NIST CAVP, Qualcomm Secure Processing Unit: https://csrc.nist.gov/projects/cryptographic-algorithm-validation-program/details?product=10813
- Arm, TrustZone for Cortex-A: https://www.arm.com/technologies/trustzone-for-cortex-a
