# Hardware security, deep dive: HSM, TEE and secure processors at silicon level

[← Hardware Security Module](../README.md)

> [!WARNING]
> **Heads-up: how this content was made.** Written from **publicly available documents** (Renesas blogs and product pages, Qualcomm public docs and certification reports, Arm architecture documentation, board-vendor datasheets) **with the help of Claude** (Anthropic's AI assistant). It explains concepts at the level public documents allow. **Register maps, fuse maps, key formats and vendor-internal block names are NDA material and are deliberately not here**: add your own notes in your own words in a private place.

This page is the **common summary**: what every hardware security block is made of and how it works inside the chip. Two pages go deeper into specific chips:

| Page | Chips |
|---|---|
| [Renesas RH850: ICU-S and ICU-M](RH850-ICU-Hardware.md) | RH850 MCUs with ICU-S (EVITA light) and ICU-M (EVITA medium, dedicated security CPU) |
| [Qualcomm: TrustZone, QTEE and secure processors](Qualcomm-QTEE-Hardware.md) | SA8155P (cockpit Gen 3), SA8255P (cockpit Gen 4), **SA8775P = Snapdragon Ride Flex** (cockpit + ADAS) |

---

## 1. Three ways to build hardware security

```mermaid
flowchart LR
    subgraph A["A. Security engine without its own CPU"]
        direction TB
        A1["Main CPU runs the security code"] --> A2["Crypto engine + protected key slots<br/>(registers only the engine can use)"]
        A3["Example: RH850 ICU-S, SHE"]
    end
    subgraph B["B. Dedicated security core (HSM)"]
        direction TB
        B1["Own CPU + ROM + private RAM + protected flash"] --> B2["Crypto engines, TRNG, key store"]
        B3["Example: RH850 ICU-M, AURIX HSM / CSRM,<br/>NXP HSE, R-Car ICUMX"]
    end
    subgraph C["C. Secure world on the application CPU (TEE)"]
        direction TB
        C1["Same CPU cores, switched to a secure state<br/>(Arm TrustZone)"] --> C2["Secure OS + trusted apps<br/>(QTEE, OP-TEE)"]
        C3["Example: Qualcomm QTEE on SA8155P / SA8255P / SA8775P"]
    end
    subgraph D["D. Isolated secure element inside the SoC"]
        direction TB
        D1["Separate subsystem: own CPU, memory, crypto,<br/>physical-attack countermeasures"] --> D2["Smartcard-class security"]
        D3["Example: Qualcomm SPU (Snapdragon mobile),<br/>Apple Secure Enclave, NXP EdgeLock"]
    end
    A --> B --> C --> D
```

| Type | Isolation comes from | Strong against | Weak against |
|---|---|---|---|
| **A. Engine only** | Key slots can be **used** but not **read** by software | Key extraction by software | Malicious code on the main CPU misusing the engine |
| **B. Dedicated core (HSM)** | Separate CPU + memory only it can reach (bus firewall) | Compromised application software | Shared power/clock: fault and side-channel attacks if not hardened |
| **C. TEE (TrustZone)** | CPU security state (NS bit) + memory/bus controllers | Compromised rich OS (Android, Linux) | Bugs in the secure OS; side channels on shared caches; physical attacks |
| **D. Secure element / SPU** | Physically separate subsystem with tamper sensors | Physical attacks, side channels (certified e.g. Common Criteria) | Limited performance; complex integration |

Real chips often **combine** them: a Qualcomm SoC has TrustZone (C) and crypto engines (A), and some Snapdragon parts add an SPU (D); an automotive ECU often pairs a SoC (C) with a safety MCU that has an HSM (B).

---

## 2. Anatomy of a hardware security module (generic)

```mermaid
flowchart TB
    subgraph HOST["Host side (application cores, untrusted)"]
        APP["Application / AUTOSAR Crypto stack"]
        MB["Mailbox + interrupt<br/>(requests, results)"]
        APP --> MB
    end
    subgraph HSM["Security subsystem (trusted)"]
        direction TB
        CPU["Security CPU<br/>(lockstep on safety parts)"]
        ROM["Boot ROM<br/>(immutable first code)"]
        RAM["Private SRAM<br/>(keys in use, stack)"]
        FL["Protected flash / data flash<br/>(firmware, key store, counters)"]
        subgraph CRY["Crypto accelerators"]
            direction LR
            AES["AES engine<br/>ECB/CBC/CTR/GCM/CMAC"]
            HASH["Hash engine<br/>SHA-2 / SHA-3"]
            PKC["Public-key engine<br/>big-number ALU: ECC, RSA"]
            TRNG["TRNG<br/>noise source + health tests"]
        end
        KS["Key slots + usage flags<br/>(e.g. MAC-only, boot-only, no export)"]
        LC["Lifecycle / debug controller<br/>(dev → prod → field return)"]
        SENS["Sensors: voltage, clock, temperature,<br/>light / glitch detectors"]
        CPU --- ROM
        CPU --- RAM
        CPU --- FL
        CPU --- CRY
        KS --> AES
        KS --> PKC
    end
    FW["Bus firewall / MPU:<br/>host cannot read HSM memory"] --- HSM
    OTP["OTP / fuses:<br/>root keys, lifecycle state, secure-boot enable"] --> HSM
    MB <--> FW
    DMA["DMA (optional):<br/>bulk data in/out of the AES engine"] <--> CRY
```

| Block | What it does at hardware level | Why it matters |
|---|---|---|
| **Boot ROM** | Mask-programmed code, fixed at manufacturing | The first instruction executed can't be changed by an attacker: root of the boot chain |
| **OTP / eFuses** | Bits that can be written once (a fuse is blown by a current pulse; antifuse or OTP cells similar) | Store root-key hashes, lifecycle state, secure-boot enable. ⛔ Permanent |
| **Protected flash / data flash** | Flash regions whose address decoder only accepts accesses from the security CPU (bus master ID check) | Key store, firmware, monotonic counters |
| **Private SRAM** | RAM on a bus the host can't reach; often cleared on reset / tamper | Keys exist in plaintext only here and inside engines |
| **Key slots + usage flags** | Hardware registers that feed keys straight into the AES/PKC engine; flags decide what a key may be used for | "Use but not read": software can ask for a CMAC but never sees the key |
| **AES engine** | Pipelined rounds in logic (one round per clock or less); modes implemented around it | Fast, constant-time symmetric crypto (SecOC CMAC, storage encryption) |
| **Hash engine** | SHA-2/SHA-3 compression function in logic | Secure boot (hash the image), HMAC, signatures |
| **PKC engine** | Big-number multiplier and modular-reduction unit (Montgomery multiplication); firmware runs ECC/RSA on top | Signature verification in secure boot, ECDH, certificate checks |
| **TRNG** | Ring-oscillator jitter or metastability → raw bits → **health tests** (repetition count, adaptive proportion: NIST SP 800-90B) → conditioning → DRBG | Unpredictable keys, nonces, challenges |
| **Bus firewall / MPU / TZASC / SMMU** | Hardware checks every bus transaction: **who** (master ID, secure/non-secure bit) may access **which address** | The actual isolation: without it the HSM is only a library |
| **Mailbox + interrupts** | Shared registers or RAM where the host posts a request; an interrupt wakes the security CPU | The only door between untrusted host and trusted HSM |
| **Lifecycle / debug controller** | State machine in fuses: development (debug open) → production (locked) → field return (re-open with authorisation) | Debug ports are the easiest physical attack path |
| **Sensors and countermeasures** | Voltage/clock glitch detectors, temperature and light sensors, redundant computation, masking, random delays | Defeat fault injection and side-channel (power, EM) attacks |

---

## 3. What happens in hardware when software asks for a MAC

```mermaid
sequenceDiagram
    participant APP as Host app (AUTOSAR Csm)
    participant MB as Mailbox (shared registers)
    participant FW as Bus firewall
    participant SC as Security CPU (HSM firmware)
    participant KS as Key slot
    participant AES as AES/CMAC engine
    APP->>MB: Write request: "CMAC, key ID 5, data at 0x2000_0000, length 64"
    APP->>MB: Ring doorbell (interrupt)
    MB->>SC: Interrupt
    SC->>FW: Read the 64 data bytes from host RAM (allowed direction)
    SC->>SC: Check: is key 5 allowed for MAC-generate? caller allowed? counter ok?
    SC->>KS: Select key 5
    KS->>AES: Key loaded directly into the engine (never visible to any CPU register)
    SC->>AES: Stream data
    AES-->>SC: 16-byte tag
    SC->>MB: Write result + status
    MB-->>APP: Interrupt: done
    Note over APP,AES: The host never sees the key. If the host is compromised,<br/>it can still ask for MACs (misuse), but can't steal the key.
```

---

## 4. Device lifecycle (common to all chips)

```mermaid
stateDiagram-v2
    [*] --> Blank: Wafer test
    Blank --> Development: Vendor keys / test mode
    Development --> Provisioned: OEM keys injected (secure factory, HSM-backed)
    Provisioned --> Production: Lock: secure boot ON, debug OFF (fuses) ⛔
    Production --> FieldReturn: Authorised debug unlock (signed, per device)
    FieldReturn --> Production: Re-lock
    Production --> Decommissioned: Key revocation / zeroise
    FieldReturn --> Decommissioned
```

---

## 5. Comparison: how each chip does it

| | **RH850 ICU-S** | **RH850 ICU-M** | **Qualcomm SA8155P** | **Qualcomm SA8255P** | **Qualcomm SA8775P (Ride Flex)** |
|---|---|---|---|---|---|
| Device type | Automotive MCU | Automotive MCU | Cockpit SoC (Gen 3) | Cockpit SoC (Gen 4) | Cockpit + ADAS SoC |
| Security architecture | **A**: engine, no own CPU | **B**: dedicated security CPU (ICUP) | **C** TrustZone TEE (QTEE) + crypto engines | **C** TrustZone (QTEE) + crypto engines | **C** TrustZone (QTEE) + crypto engines, mixed criticality |
| Who runs the security code | Main CPU (PE1) | ICU-M's own processor, exclusively | App CPU cores in the secure state (EL3 / S-EL1) | Same | Same |
| Root of trust | Boot logic in OTP; boot MAC key protected in ICU-S | Boot logic in ICU-M-only code storage; key in ICU-M data flash | PBL in mask ROM + OEM root-cert hash in QFPROM fuses | Same | Same |
| Secure boot crypto (public info) | **CMAC only** | **CMAC + RSA signatures** | X.509 chain + signatures over a hash table | Same | Same (+ UEFI Secure Boot on the public IoT twin) |
| How the host asks for crypto | Special function registers of ICU-S | Mailboxes in shared memory + inter-processor interrupts | Secure monitor call (SMC) into QTEE; kernel crypto drivers for HW engines | Same | Same |
| EVITA / safety class (public) | ≈ EVITA light | EVITA medium | – | ASIL B target (SEooC) | **ASIL D** target (SEooC) |
| Strength | Small, cheap, fast boot check | Software-independent security; host compromise doesn't expose keys | Huge performance, rich TA ecosystem, storage encryption | Same, newer generation | Same + designed so cockpit and ADAS can share one chip |
| Main risk | Host CPU compromise = misuse of engine | Mailbox/API design, fault attacks | Secure-OS bugs, side channels on shared CPU, hypervisor bugs | Same | Same + interference between criticality domains |

### How they differ in one paragraph

- **ICU-S** is a crypto engine with protected keys that the main CPU drives: cheapest and fastest, but the security code runs on the same CPU as the application.
- **ICU-M** adds a **separate processor** that alone touches the crypto engines and secure flash; the application can only ask through a mailbox. This is the classic automotive **HSM** model (like AURIX, NXP HSE).
- **Qualcomm SA8155P / SA8255P / SA8775P** don't use an MCU-style HSM for applications; they split the **application CPU itself** into normal and secure worlds with Arm **TrustZone**, and run **QTEE** in the secure world. Isolation comes from the CPU security state, memory/bus controllers and the SMMU, plus fused secure boot. SA8775P (Ride Flex) adds **mixed criticality**: safety-relevant ADAS and non-safety cockpit on one chip, so isolation must also guarantee timing and freedom from interference.
- Separately, Qualcomm's **SPU** (documented for Snapdragon mobile chips) is a type **D** isolated secure element; whether a specific automotive part has one is not stated in public documents.

Why do you see both in one ECU? The **SoC** (TrustZone/QTEE) protects Android/QNX data and media keys, while the **safety MCU** (RH850 ICU-M, AURIX HSM) protects CAN/SecOC keys and verifies its own code: see the [IVI unit architecture](../../17_Automotive-IVI-Unit/01-Architecture.md).

---

## 5a. EVITA full, medium and light

EVITA (an EU research project, 2008–2011) defined three **HSM profiles** for vehicles. They are still the common language for "how strong is this HSM" (e.g. Renesas ICU-S ≈ light, ICU-M = medium).

```mermaid
flowchart LR
    F["EVITA FULL<br/>V2X unit, external interfaces<br/>HW ECC-256 + HW hash + AES<br/>own CPU, counters, clock"] --> M["EVITA MEDIUM<br/>in-vehicle ECUs (gateway, domain)<br/>HW AES, ECC + hash in software<br/>own (smaller) CPU"]
    M --> L["EVITA LIGHT<br/>sensors / actuators<br/>HW AES only, RNG,<br/>tiny memory, no CPU"]
```

| Feature | **Full** | **Medium** | **Light** |
|---|---|---|---|
| Intended use | V2X communication and ECUs connecting **external interfaces** to the in-vehicle network | **In-vehicle** communication between ECUs | **Sensors / actuators** under strict cost limits |
| Asymmetric crypto (ECC-256, NIST P-256: ECDSA, ECIES) | **Hardware** accelerated | **Software only** (on the HSM CPU) | None |
| Symmetric crypto (AES-128: ECB, CBC, GCM, CMAC) | Hardware | Hardware | Hardware (its main engine) |
| Hash (Whirlpool in the EVITA design; SHA-2 in today's products) | **Hardware** | Software | Not part of the profile |
| Random numbers | Evaluated PRNG seeded from a TRNG | Same as full | Hardware RNG |
| Secure CPU | Full internal processor | Somewhat weaker processor | **No** CPU, only a minimal set of blocks |
| Secure memory | Internal volatile + non-volatile (≈ 64 kB NV for security roots mentioned) | Same type | Very small, optional |
| Monotonic counters | At least 16 × 64-bit | Not specified | Not specified |
| Clock | Tick counter, optional UTC sync | Not specified | UTC clock |
| Why it exists | Verify many V2X signatures quickly | Cheaper: drops hardware ECC and hash to save cost, area and power | Cheapest: just enough for symmetric MACs |
| Today's examples (approximate) | V2X HSMs, AURIX TC3xx/TC4x HSM (has HW ECC + SHA-2), NXP HSE | **RH850 ICU-M**, many MCU HSMs | **RH850 ICU-S**, **SHE** |

**How to remember it:** *full* = everything in hardware (fast signatures for V2X); *medium* = own CPU + hardware AES, signatures slowly in software; *light* = only a hardware AES with protected keys.

> Note: modern HSMs don't map exactly onto the 2011 profiles: many "medium-class" MCU HSMs now add hardware ECC and SHA-2, and newer designs add post-quantum support. Use EVITA levels as a rough class, and check the datasheet for the real feature list.

Prototype numbers from the EVITA paper (FPGA, for scale only): hardware ECDSA ≈ 480 signatures/s generate and ≈ 436/s verify, against ≈ 30 and 15/s in software; AES-128 ≈ 76 Mbit/s in hardware.


---

## 6. Physical attacks and hardware countermeasures

| Attack | How it works | Countermeasure in hardware |
|---|---|---|
| **Debug port access** (JTAG/SWD) | Halt the CPU, read memory | Lifecycle fuses, authenticated debug unlock |
| **Voltage / clock glitching** | Short spike makes the CPU skip an instruction (e.g. the signature check) | Glitch detectors, redundant checks, non-trivial success values, lockstep cores |
| **Electromagnetic / laser fault injection** | Flip bits at a precise location and time | Light sensors, duplicated logic, error-detecting codes, random delays |
| **Power / EM side channels** (SPA, DPA, CPA) | Measure power while AES/ECC runs; correlate with key hypotheses | Masking, shuffling, noise generators, constant-time algorithms |
| **Cache / microarchitectural side channels** | Secure and normal worlds share caches and predictors | Cache partitioning/flushing on world switch, constant-time code in the TEE |
| **Cold boot / bus probing** | Read DRAM or external buses | Keys only in on-chip SRAM, memory encryption, no keys on external buses |
| **Chip decapping / microprobing** | Remove package, probe internal wires | Active shield mesh, encrypted buses (secure-element class, type D) |

> ⚠ Fault-injection and side-channel experiments only on your own lab boards (e.g. a spare STM32), never on vehicles or devices you don't own.

## 7. Try it in the home lab

| Exercise | Board | Shows |
|---|---|---|
| Use the STM32U5 AES/PKA/HASH/RNG peripherals and TrustZone-M (SAU) | [STM32 B-U585I-IOT02A](../../01_Home-Lab/07-STM32-Discovery.md) | Type A + B ideas on a cheap MCU |
| Run OP-TEE in QEMU: call a trusted app from Linux | [OP-TEE lab](../../01_Home-Lab/04-Raspberry-Pi-OP-TEE.md) | Type C (TrustZone TEE) |
| SHE M1–M5 key update emulator | [SHE project](../SHE/) | Key slots with usage flags |
| Read secure-boot / debug state on the Dragon Q6A | [Q6A secure boot](../../02_Development-Boards/Dragon-Q6A-QCS6490/Secure-Boot-and-APDP/) | Qualcomm fuses and debug policy |

## References

- Renesas, *Achieving a Root of Trust with Secure Boot in Automotive RH850 and R-Car Devices*, part 2: https://www.renesas.com/br/en/blogs/achieving-root-trust-secure-boot-automotive-rh850-and-r-car-devices-part-2
- Qualcomm Linux / Dragonwing security features (TrustZone, QTEE, crypto): https://dragonwingdocs.qualcomm.com/System/Security/security-features
- Qualcomm SPU, NIST CAVP entries and Common Criteria report: https://csrc.nist.gov/projects/cryptographic-algorithm-validation-program/details?product=10813 · https://www.commoncriteriaportal.org/files/epfiles/NSCIB-CC-0436062-CR%20v1.0.pdf
- Thundercomm / Lantronix Ride SX 4.0 (SA8775P "Flex SoC", SA8255P, ASIL targets): https://thundercomm.com/product/sa8255p-sa8775p-automotive-development-platform
- Arm TrustZone for Cortex-A: https://www.arm.com/technologies/trustzone-for-cortex-a
- NIST SP 800-90B (entropy sources): https://csrc.nist.gov/pubs/sp/800/90/b/final
- Wolf & Gendrullis, *Design, Implementation, and Evaluation of a Vehicular Hardware Security Module* (EVITA HSM full / medium / light): https://evita-project.org/Publications/WG11.pdf
