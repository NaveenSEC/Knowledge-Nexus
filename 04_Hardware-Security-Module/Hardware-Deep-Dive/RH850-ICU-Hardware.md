# Renesas RH850 at hardware level: ICU-S and ICU-M

[← Hardware deep dive](README.md)

> [!WARNING]
> **Heads-up: how this content was made.** Written from **public Renesas material** (blogs, product and software pages) **with the help of Claude** (Anthropic's AI assistant). It describes the concepts Renesas has published; it does not contain register names, memory maps or firmware APIs (those are NDA). Check the user manual and security manual of your exact RH850 device.

RH850 is Renesas' automotive MCU family (body, chassis, powertrain, gateway, zone controllers). Its security block is called the **ICU** (Intelligent Cryptographic Unit), in two variants:

| | **ICU-S** | **ICU-M** |
|---|---|---|
| Public classification | Equivalent of **EVITA light** | Meets the **EVITA medium** use case |
| Own security CPU | **No**: security code runs on the main CPU (PE1) | **Yes**: a separate processor (**ICUP**) runs security software by itself |
| Where the first boot logic lives | **OTP** memory | **Secure code storage** only ICU-M can access |
| Boot key | Boot MAC key and MAC slots protected inside ICU-S | Key in **protected ICU-M data flash** |
| Secure boot algorithm | **CMAC only** (NIST SP 800-38B) | **CMAC and RSA** signatures |
| How the main CPU uses it | Through ICU-S **special function registers** | Through **mailboxes in shared memory + inter-processor interrupts**; the ICUP alone touches crypto engines and secure flash |
| Typical devices | Smaller / cost-sensitive RH850 | RH850/U2x and other high-end parts (ICU-M is also inside R-Car SoCs) |

## 1. ICU-S: crypto engine driven by the main CPU

```mermaid
flowchart LR
    subgraph MCU["RH850 with ICU-S"]
        direction TB
        PE1["Main CPU core PE1<br/>(runs application AND the security code)"]
        OTP["OTP: initial boot program<br/>(can't be changed)"]
        subgraph ICUS["ICU-S"]
            direction TB
            SFR["Special function registers<br/>(command, data, status)"]
            AES["AES / CMAC engine"]
            KEY["Protected key + MAC slots<br/>(not readable by software)"]
            SDF["Secure data flash<br/>(reference MACs)"]
            SFR --> AES
            KEY --> AES
        end
        CF["Code flash: Program A (bootloader),<br/>Program B (application)"]
        OTP --> PE1
        PE1 -- "register access" --> SFR
        PE1 --> CF
    end
```

**Secure boot with ICU-S (staged):**

1. After reset, PE1 runs the **boot program in OTP**.
2. It asks ICU-S to compute the **CMAC of Program A** with the protected boot key and compares it with the reference MAC (which can be kept in secure data flash managed by ICU-S).
3. If it matches, Program A runs and checks **Program B** the same way.

**What this protects:** the key can't be read out, and the first check runs from unchangeable OTP. **What it doesn't:** if application code on PE1 is compromised later, it can still drive the engine (misuse), because there is no separate security CPU.

## 2. ICU-M: a dedicated security processor

```mermaid
flowchart LR
    subgraph MCU["RH850 with ICU-M"]
        direction TB
        subgraph HOST["Host side"]
            PE["Application cores PE0..PEn<br/>(AUTOSAR Classic)"]
            CF["Code flash: bootloader + application"]
        end
        subgraph ICUM["ICU-M (trusted)"]
            direction TB
            ICUP["ICUP: security CPU<br/>(only master allowed below)"]
            SCS["Secure code storage<br/>(ICU-M firmware, boot logic)"]
            IDF["ICU-M data flash<br/>(keys, reference values, counters)"]
            ACC["Crypto accelerators<br/>(AES/CMAC, hash, RSA/PKC, TRNG)"]
            ICUP --- SCS
            ICUP --- IDF
            ICUP --- ACC
        end
        MBX["Shared-memory mailboxes<br/>+ inter-processor interrupts"]
        PE <--> MBX <--> ICUP
        ICUP -. "reads image to verify" .-> CF
    end
    style ICUM fill:#e6f4ea,stroke:#1F7A55
```

**Secure boot with ICU-M:**

```mermaid
sequenceDiagram
    participant ICUP as ICUP (security CPU)
    participant FL as Code flash
    participant PE1 as Host core PE1
    Note over ICUP: Reset: ICUP is the boot processor, host cores wait
    ICUP->>ICUP: Run boot logic from secure code storage
    ICUP->>FL: Read Program A (bootloader)
    alt Symmetric
        ICUP->>ICUP: CMAC(Program A) with key from ICU-M data flash == reference?
    else Asymmetric
        ICUP->>ICUP: Hash(Program A), verify RSA signature with stored public key
    end
    ICUP->>PE1: OK → release PE1 (start Program A)
    PE1->>ICUP: Later requests via mailbox (verify Program B, SecOC CMAC, key update)
    Note over ICUP,PE1: On failure: keep PE1 in reset or start only a recovery loader, keys tied to secure boot stay locked
```

**Why ICU-M is stronger:** the security code, keys and crypto engines live behind a separate CPU and a bus firewall. A compromised application can only *ask* through the mailbox, and the ICU-M firmware decides whether to answer (key usage flags, caller checks, counters).

## 3. Inside the hardware: what to look for in the manual

| Topic | Question to answer for your device | Why |
|---|---|---|
| Bus master IDs and firewall | Which bus masters (PE, DMA, ICUP) can reach which memory? | This is the real isolation |
| Key storage | Where are keys stored, how are they written (provisioning), can they be erased/updated? | Key lifecycle |
| Secure boot configuration | Option bytes / settings that enable secure boot and choose CMAC vs signature | Mis-configuration = no secure boot |
| Debug | ID code / authentication for the debug interface; ICU-M debug separate? | Physical attack path |
| Start-up time | How long does verifying N KB take (CMAC vs RSA)? | Automotive start-up budgets (e.g. CAN network wake-up) |
| Fault countermeasures | Lockstep cores, ECC on memories, clock/voltage monitors | Glitch attacks on the boot check |
| Firmware | Renesas ICU-M firmware vs third-party HSM firmware (e.g. ETAS CycurHSM) | Which API AUTOSAR Crypto uses |

## 4. Where RH850 fits next to SoCs

- In an [IVI unit](../../17_Automotive-IVI-Unit/01-Architecture.md), an RH850 (or AURIX / S32K) often is the **safety MCU** next to a Qualcomm SoC: it owns CAN, SecOC keys, power and the SoC watchdog.
- Renesas also builds ICU-M class security into R-Car SoCs (ICUMX on Gen4): see [R-Car Gen4 secure boot](../../03_Security-Architecture/Renesas-R-Car-Gen4-Secure-Boot/).

## Related

- [Generic deep dive and comparison](README.md#5-comparison-how-each-chip-does-it)
- [RH850 secure boot](../../03_Security-Architecture/RH850-Secure-Boot/) · [HSM concept](../../03_Security-Architecture/HSM-Concept/) · [HSM](../HSM/) · [SHE](../SHE/)

## References

- Renesas blog, part 2 (ICU-S vs ICU-M, secure boot methods): https://www.renesas.com/br/en/blogs/achieving-root-trust-secure-boot-automotive-rh850-and-r-car-devices-part-2
- Renesas automotive security (devices and security software): https://www.renesas.com/en/key-technologies/security/automotive-security
- EVITA project (HSM levels full / medium / light): https://www.evita-project.org
