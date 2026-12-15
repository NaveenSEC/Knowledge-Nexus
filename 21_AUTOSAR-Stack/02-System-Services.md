# 02 · System services: Os, EcuM, BswM, RTE/SchM, Det, Dem, FiM, WdgM, StbM, ComM

[← Module list](01-Module-List.md) · Next: [Communication stack](03-Communication-Stack.md)

> [!WARNING]
> **Heads-up: how this content was made.** Paraphrased from public AUTOSAR SWS documents (EcuM, BswM, Os, Dem, WdgM, StbM) **with the help of Claude** (Anthropic's AI assistant), 15 Dec 2026. Parameter names follow the SWS; your configuration tool may differ slightly.

## 1. Startup: what runs before `main` and before the first task

```mermaid
sequenceDiagram
    participant HW as Reset / HSM
    participant SU as Startup code (vendor)
    participant E as EcuM
    participant OS as Os
    participant B as BswM
    participant R as RTE / SWCs
    HW->>HW: HSM boots first, verifies boot loader / app (secure boot, see 06)
    HW->>SU: Release host core
    SU->>SU: Init stack, copy .data, zero .bss, core clocks (minimal)
    SU->>E: main() → EcuM_Init()
    Note over E: STARTUP I (before OS)
    E->>E: Select PB config (EcuM_DeterminePbConfiguration)
    E->>E: Driver init list zero: Det_Init, Dem_PreInit, Mcu_Init (PLL, clocks), Port_Init, Gpt_Init, Wdg_Init …
    E->>E: Read reset/wakeup reason (Mcu_GetResetReason)
    E->>OS: StartOS(appMode)
    Note over E: STARTUP II (OS running)
    OS->>E: EcuM_StartupTwo() (from init task)
    E->>E: SchM_Init, BswM_Init, driver init list one (Can, Spi, Fls/Mem, Crypto …)
    E->>B: BswM takes over: init rest via action lists
    B->>B: NvM_Init + NvM_ReadAll (wait for completion)
    B->>B: Com/PduR/CanIf/CanSM/ComM/Dcm/Dem_Init, Csm/CryIf/KeyM_Init, SecOC_Init, IdsM_Init
    B->>R: Rte_Start(), request RUN mode
    R->>R: SWC init runnables, then periodic runnables
```

Security hooks in this sequence:

- **Secure boot result** must be known **before** BswM enables communication and before keys are used (see [06 §3](06-HSM-Integration.md#3-secure-boot-integration)).
- Csm/CryIf/Crypto are initialised **after** the HSM IPC is ready; Crypto driver init usually waits for an "HSM ready" flag.
- KeyM and SecOC need NvM data (counters, certificates) → init **after `NvM_ReadAll`**.

## 2. Shutdown and sleep

```mermaid
stateDiagram-v2
    [*] --> STARTUP
    STARTUP --> RUN: BswM rules: all init done
    RUN --> POST_RUN: no RUN request (ComM released, ignition off)
    POST_RUN --> SHUTDOWN: NvM_WriteAll done (freshness counters!)
    POST_RUN --> RUN: new request / wakeup
    SHUTDOWN --> SLEEP: EcuM_GoSleep (selected sleep mode)
    SHUTDOWN --> OFF: EcuM_GoDown → Mcu_PerformReset / power off
    SLEEP --> STARTUP: validated wakeup
```

Security relevance: **SecOC freshness counters, IdsM storage, Dem security DTCs and attempt counters (0x27)** must be written in `NvM_WriteAll` at POST_RUN; otherwise a power cycle resets them (replay/brute-force risk).

## 3. Module-by-module

| Module | What you configure | Security notes |
|---|---|---|
| **Os** | Tasks (priority, preemptive), ISRs (cat 1/2), alarms, counters, schedule tables, **OS-Applications** (trusted / non-trusted), memory regions (MPU), timing protection, cores, spinlocks | Use **non-trusted OS-Applications + MPU** to separate QM code from security code (Csm callers, key handling). Scalability class SC3/SC4 needed for memory protection. ProtectionHook → controlled reaction |
| **RTE / SchM** | Runnables mapping to tasks, port connections, exclusive areas | Generated code: no secrets in RTE buffers; use client-server to Csm, not sender-receiver for keys |
| **EcuM** | Init lists, sleep modes, wakeup sources, reset modes, `EcuMFixed` vs `EcuMFlex` | Check reset reason (watchdog/fault-injection detection) |
| **BswM** | Mode request ports, rules (logical expressions), action lists | Gate communication on secure-boot status; R24-11: start/stop **qualified security event** transmission via BswM |
| **ComM** | Channels, users, PNC | Keep diagnostic channel closed unless needed |
| **Det** | Development error reporting, hooks | Disable or route in production; never print secrets |
| **Dem** | Events, DTCs, operation cycles, memory (primary/user-defined), debouncing | Map security events (SecOC verify fail counts, auth failures) to DTCs if the OEM wants them in DTC memory |
| **FiM** | Function IDs, inhibition conditions | Inhibit functions (e.g. remote start) after security DTCs |
| **WdgM** | Supervised entities, checkpoints, alive/deadline/**logical supervision** | Logical (program-flow) supervision detects skipped code paths: also a fault-injection countermeasure |
| **StbM** | Time bases, time-sync slaves/masters, time validation (R23-11) | Time can be a SecOC freshness source; **secured time sync** (R22-11) authenticates time messages |
| **Tm** | Time measurement | – |
| **HTMSS** | HW tests at startup/shutdown | Obsolete in R25-11 |
| **SwCluC** | Software-cluster connections | – |
| **Arti** | Tracing hooks | Disable trace export in production or protect it |

## 4. OS protection for security code

```mermaid
flowchart LR
    subgraph TRUSTED["Trusted OS-Application (core 0)"]
        BSW["BSW incl. Csm, CryIf, Crypto, SecOC, KeyM"]
    end
    subgraph NT1["Non-trusted OS-App A"]
        SWCQ["QM application SWCs"]
    end
    subgraph NT2["Non-trusted OS-App B"]
        SWCS["Security SWCs (FVM, 0x29 logic)"]
    end
    SWCQ -- "RTE client-server<br/>(trusted function call)" --> BSW
    SWCS -- "RTE" --> BSW
    MPU["MPU: each OS-App only writes its own RAM;<br/>HSM shared RAM only for Crypto driver"]
    MPU -.-> TRUSTED
    MPU -.-> NT1
    MPU -.-> NT2
```

## References

- AUTOSAR CP SWS ECU State Manager, BSW Mode Manager, OS, Diagnostic Event Manager, Watchdog Manager, Synchronized Time-Base Manager (R25-11), https://www.autosar.org/fileadmin/standards/R25-11/CP/
