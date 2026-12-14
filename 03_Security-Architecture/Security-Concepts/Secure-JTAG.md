# Secure JTAG (Secure Debug)

> [!WARNING]
> **Heads-up: how this content was made.** Written from public documents (Qualcomm whitepapers and Dragonwing docs, Arm CoreSight / ADIv6 public material, Linaro) **with the help of Claude** (Anthropic's AI assistant). Debug-unlock token formats and keys of real products are NDA and are not included. ⛔ marks irreversible steps.

JTAG and other debug ports give full control of a chip: halt the CPU, read any memory, read keys. They are essential during development and must be closed in production, yet field returns still need analysis. Secure debug solves this with fuses that close debug, plus a signed, device-bound way to reopen it.

## The concept (any chip)

- **Invasive debug** (JTAG halt, step, memory access) vs **non-invasive debug** (trace, performance monitoring, logs)
- **Debug domains:** the application processor, the secure world (TEE), and each subsystem (modem, DSP, …) can be opened or closed separately
- **Lifecycle:** development (open) → production (closed by fuses) → field return (reopened for one device only)
- **Authorised unlock:** a signed token or policy, bound to one device's serial number, reopens selected debug features
- **Key protection:** reopening debug must make production keys unavailable, so a debugger can't extract them

## Flow 1: debug lifecycle states

```mermaid
stateDiagram-v2
    [*] --> Blank: wafer / blank part
    Blank --> Development: open, test keys
    Development --> Production: EOL closes debug ⛔ (fuses / HSM lifecycle)
    Production --> FieldReturn: signed, device-bound unlock (temporary)
    FieldReturn --> Production: reset / token expiry → closed again
    Production --> Decommissioned: keys destroyed ⛔
    FieldReturn --> FailureAnalysis: permanent RMA state ⛔ (production keys erased first)
    FailureAnalysis --> [*]
    Decommissioned --> [*]
```

| State | JTAG/SWD | Trace | Secure world debug | Production keys |
|---|---|---|---|---|
| Development | Open | Open | Open | Test keys only |
| Production | **Closed** | Closed (or non-invasive only, by policy) | Closed | Available to HSM only |
| Field return (token) | Opened for **this** serial, selected domains | As token allows | Usually still closed | **Blocked / derived keys changed** |
| RMA / failure analysis | Open | Open | Open | **Erased** ⛔ |

## Flow 2: authenticated debug unlock (challenge-response)

```mermaid
sequenceDiagram
    participant E as Engineer + debugger
    participant S as OEM debug-authorisation server (HSM)
    participant D as Device (debug access port + HSM / ROM)
    E->>D: Read device ID + request challenge (via DAP mailbox / UDS / EUD)
    D->>D: TRNG nonce, store in RAM, start timeout
    D-->>E: device_id (serial), nonce, lifecycle state
    E->>S: Request: device_id, nonce, requested domains, ticket / justification
    S->>S: Check role + approval (4-eyes), log request
    S->>S: Sign token {device_id, nonce, domains, expiry, SVN} with debug-auth key
    S-->>E: Signed token
    E->>D: Send token
    D->>D: Verify signature with OTP-anchored public key, check device_id = own, nonce match, expiry, domains allowed in this lifecycle
    D->>D: Fault-hardened double check
    D->>D: Block production keys (HSM key-usage lock / KDF input changes)
    D->>D: Open ONLY requested domains (DBGEN / NIDEN / SPIDEN equivalents)
    D-->>E: Debug opened, event logged (persisted counter)
    Note over D: Power cycle or timeout → closed again
```

Design rules:

- Token bound to **one device** (serial / UID) and **one nonce**: no replay, no reuse on other devices.
- **Least privilege:** non-secure apps domain only unless the secure world must be debugged.
- Opening debug must **change what keys are reachable** (Qualcomm: enabling TEE JTAG disables hardware key generation security).
- **Persist an unlock counter / log** so a reopened device is visible in diagnostics.
- Disable **all** debug paths: JTAG, SWD, EUD over USB, UART consoles, boot-mode straps, test modes, BootROM USB download (or require signed images there).

## Flow 3: closing debug at end of line

```mermaid
flowchart LR
    A["Signed SW flashed + secure boot verified"] --> B["Program debug-auth public key hash ⛔"]
    B --> C["Blow debug-disable fuses per domain ⛔<br/>(apps, secure, subsystems, EUD)"]
    C --> D["Lock fuse write permission ⛔"]
    D --> E["EOL test: debugger must NOT attach,<br/>UART must be silent / locked"]
    E --> F["Log result per serial"]
```

Regulatory angle (R155 Annex 5 physical/debug threats, GB 44495 interface requirements, ISO/SAE 21434 production control plan): [Regulations mapping](Regulations-Mapping.md#32-secure-debug-jtag--swd--eud--uart-consoles).

## How it works on Qualcomm chips

- **Debug-disable fuses (QFPROM).** Qualcomm's public fuse tables list separate OEM fuses per domain, for example:
    - `APPS_DBGEN_DISABLE`: disables application-processor invasive debug (JTAG and monitor mode)
    - `APPS_NIDEN_DISABLE`: disables application-processor non-invasive debug (trace and performance monitoring)
    - `SHARED_QSEE_SPNIDEN_DISABLE`, `SHARED_MSS_DBGEN_DISABLE`, `SHARED_CP_DBGEN_DISABLE`: secure-world and subsystem buckets
- **Debug disable is part of secure boot.** Qualcomm's own "enable secure boot" steps include disabling debug and JTAG access, together with image authentication, anti-rollback and write-protecting the fuse regions.
- **Signed debug policy.** A debug policy image, made with SecTools, can re-enable JTAG (invasive debug), RAM dumps and TrustZone logging (non-invasive debug) on secure devices. It is bound to device serial numbers.
- **Keys are protected.** Qualcomm states that enabling JTAG on the TEE subsystem disables the device's security for hardware key generation.
- **Debug over USB (EUD).** Many Snapdragon chips have Embedded USB Debug, a JTAG-like path through the USB port. It is controlled by the same debug fuses and the OEM-signed debug policy.

## How it differs across generations

| | Earlier design ([v1.0](https://qualcomm.com/documents/secure-boot-and-image-authentication-technical-overview)) | v2 design ([v2.0](https://qualcomm.com/documents/secure-boot-and-image-authentication-technical-overview-v20)) | Latest design with TME ([v3.0](https://www.qualcomm.com/content/dam/qcomm-martech/dm-assets/documents/secure-boot-and-image-authentication.pdf)) |
|---|---|---|---|
| Debug settings in image metadata | In certificate fields | Debug capability + serial-number binding in the metadata field | Adds an explicit **debug lock** and **development lifecycle** field |
| Who can reopen debug | Signed images for listed serial numbers | Signed images for listed serial numbers | Same, and a signer can stop later debug activation through early boot images |
| Root of the decision | Fuses + boot loader | Fuses + XBL_SEC | Fuses + TME |

## Qualcomm automotive chips

The automotive SoCs below are the ones most often met in cockpit and ADAS projects. Public sources rarely say which security generation each chip uses; that is in Qualcomm's SecTools and chip security guides, available to licensed customers. Fill in the **Your notes** column from those, in your own words, and keep NDA details out of this public repository.

| Chip | Public notes | Debug domains to check | Your notes |
|---|---|---|---|
| SA8155P | — | Apps, TEE, subsystems, EUD | |
| SA8195P | — | Apps, TEE, subsystems, EUD | |
| SA8295P | — | Apps, TEE, subsystems, EUD | |
| SA8255P | Lemans family; platform resources run in a firmware VM, so check that VM's debug settings too | Apps, TEE, firmware VM, subsystems, EUD | See [SA8255 secure JTAG](../Qualcomm-SA8255-Secure-JTAG/) |
| SA8775P | Lemans family; IoT sibling QCS9100 has public debug-fuse and debug-policy docs | Apps, TEE, subsystems, EUD | |
| SA8540P / SA8650P | — | Apps, TEE, subsystems, EUD | |

## What to check on a new chip

- [ ] Full list of debug-disable fuses and which ones Qualcomm can override
- [ ] Whether EUD exists and how it is disabled
- [ ] Debug-policy format, what it can re-enable, and how serial numbers are bound
- [ ] What happens to keys and RPMB data when debug is reopened
- [ ] Your organisation's approval and logging process for debug unlock

## Sources

- [Secure Boot and Image Authentication, Technical Overview (latest, v3.0, 2024)](https://www.qualcomm.com/content/dam/qcomm-martech/dm-assets/documents/secure-boot-and-image-authentication.pdf), Qualcomm
- [Secure Boot and Image Authentication, Technical Overview v2.0](https://qualcomm.com/documents/secure-boot-and-image-authentication-technical-overview-v20), Qualcomm, 2019
- [Secure Boot and Image Authentication, Technical Overview v1.0](https://qualcomm.com/documents/secure-boot-and-image-authentication-technical-overview), Qualcomm, published January 2017
- [Qualcomm product security technical resources](https://www.qualcomm.com/company/product-security/technical-resources) (list of whitepapers and dates)
- [Dragonwing: Enable secure boot](https://dragonwingdocs.qualcomm.com/System/Security/enable-secure-boot) and [Sign and flash the images](https://dragonwingdocs.qualcomm.com/System/Security/sign-and-flash-the-images), Qualcomm (IoT chips, incl. QCS9100 of the Lemans family)
- [Dragonwing: Set the QFPROM fuses](https://dragonwingdocs.qualcomm.com/System/Security/set-the-qfprom-fuses), Qualcomm
- [Dragonwing: Debug Qualcomm TEE and secure devices](https://dragonwingdocs.qualcomm.com/System/Security/debug-qualcomm-tee-and-secure-devices), Qualcomm
- [The hidden JTAG in your Qualcomm/Snapdragon device's USB port](https://www.linaro.org/blog/hidden-jtag-qualcomm-snapdragon-usb/), Linaro
- [Linux kernel discussion: SA8255P as a Lemans family SoC](https://lkml.iu.edu/2605.0/06892.html), LKML
- [CVE-2024-45555](https://vulnerability.circl.lu/vuln/cve-2024-45555) (boot verification issue listing the affected automotive SoCs)
