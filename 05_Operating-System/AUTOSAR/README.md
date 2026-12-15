# AUTOSAR security

> Full stack walk-through (all BSW modules, HSM integration, release evolution R21-11 → R25-11): [21_AUTOSAR-Stack](../../21_AUTOSAR-Stack/README.md)

**AUTOSAR** standardises ECU software architecture. The **Classic Platform** is static, runs on microcontrollers (AURIX, RH850, S32K) on OSEK-style RTOS, with a generated RTE. The **Adaptive Platform** is dynamic, POSIX-based and service-oriented, for high-performance computers (Qualcomm SA8xxx, NXP S32G). Both define security modules that this page maps out.

![AUTOSAR security stack](AUTOSAR_Security_Stack.png)

## Classic vs Adaptive

| | Classic Platform | Adaptive Platform |
|---|---|---|
| Hardware | MCU (Cortex-R/M, TriCore, RH850) | MPU/SoC (Cortex-A), often with a hypervisor |
| OS | AUTOSAR OS (OSEK based), static tasks | POSIX (PSE51) OS: Linux, QNX, ... |
| Communication | Signals and PDUs over CAN, LIN, FlexRay, Ethernet | Services over **SOME/IP** (`ara::com`), DDS |
| Configuration | Fully at build time (ARXML → generated code) | Manifests, processes can start/stop, updates at run time |
| Language / rules | C, **MISRA C** | C++14/17, **AUTOSAR C++14 / MISRA C++:2023** |
| Security modules | CSM, CryIf, Crypto Driver, **SecOC**, KeyM, **IdsM**, DCM (0x27/0x29), FiM | `ara::crypto`, IAM, UCM (signed updates), IdsM, TLS/IPsec, SecOC |

## The Classic crypto stack (and where the HSM fits)

```
SWC ──RTE──► CSM (Crypto Service Manager)        job-based API: MAC, encrypt, sign, verify, random, key exchange
               │
               ▼
             CryIf (Crypto Interface)             routes each job to a "channel"
               │                       │
               ▼                       ▼
     Crypto Driver (software)   Crypto Driver (hardware) ──► HSM / SHE firmware (keys never leave it)
```
Jobs are **synchronous or asynchronous**, keys are referenced by **CryptoKeyId**, not by bytes. Key material is provisioned through **KeyM** (certificates, key derivation) or directly into the HSM at the factory.

## SecOC: authenticated PDUs

| Field | Typical size | Purpose |
|---|---|---|
| Authentic PDU (payload) | up to the bus limit | the signal data |
| Freshness value (truncated) | 8–32 bits sent, full counter kept | stops replays |
| MAC (truncated CMAC/HMAC) | 24–64 bits | stops forgery |

The receiver rebuilds the full freshness value, recomputes the MAC through CSM, and rejects mismatches. Failures go to the IdsM. Our **[SecOC lab](../../06_Cryptography/labs/04_cmac_secoc.py)** implements the "24-bit CMAC + 8-bit freshness" style end to end.

## Intrusion detection: IdsM → IdsR

Modules report **security events** (SecOC MAC failure, UDS 0x27/0x29 failure, firewall drop, unexpected CAN ID) to the **IdsM**. It filters and qualifies them and forwards them (via the **Security Event Memory** or a SOME/IP/DoIP channel) to an **IdsR** (reporter) and on to the OEM's vehicle security operations centre (VSOC). This is how UN R155's monitoring requirement is met.

## Diagnostics security in DCM

| Service | Classic approach | Weakness / improvement |
|---|---|---|
| 0x27 SecurityAccess | seed/key with a shared secret algorithm | one leak unlocks every vehicle → use per-ECU keys at least |
| **0x29 Authentication** | certificate exchange + proof of ownership (APCE), or challenge–response with ACR | per-tester identity, role-based access, revocation |
| Session/timeouts, attempt counters | DCM configuration | lockout must survive resets |

See the [Diagnostic Sessions folder](../../03_Security-Architecture/Diagnostic-Sessions/) and the [UDS ECU simulator](../../01_Home-Lab/05-CAN-and-Automotive-Network.md#part-b-uds-diagnostics-over-can).

## Adaptive Platform security functional clusters

| Cluster | Security role |
|---|---|
| `ara::crypto` (Cryptography) | Crypto providers, key storage, X.509; backed by an HSM/TEE |
| Identity and Access Management (IAM) | Which application may use which service/interface (policy decision + enforcement) |
| Update and Configuration Management (UCM) | Only signed, authenticated software packages are installed (UN R156) |
| Communication Management (`ara::com`) | SOME/IP with optional TLS/DTLS or SecOC; service-level access control |
| Execution Management | Starts only authenticated executables; resource limits per process |
| Intrusion Detection (IdsM) | Same event model as Classic |

## Hands-on

- **[AUTOSAR on Raspberry Pi 4](AUTOSAR-on-Raspberry-Pi-4.md)**: Adaptive platform on Linux (Execution Management start-up, boot-time lab) and the Classic startup order simulated with Trampoline.
- [SHE project](../../04_Hardware-Security-Module/SHE/): the key update protocol (M1–M5) and CMAC that a Crypto Driver talks to.
- [Crypto lab 04](../../06_Cryptography/labs/04_cmac_secoc.py): SecOC with replay and tamper detection.
- [Home Lab guide 5](../../01_Home-Lab/05-CAN-and-Automotive-Network.md) and [guide 7](../../01_Home-Lab/07-STM32-Discovery.md): CAN, UDS and an MCU "ECU".
- [Coding Rules](../../10_Coding-Rules/): MISRA C (Classic) and MISRA C++/AUTOSAR C++14 (Adaptive).

## References

- AUTOSAR standards (free download): https://www.autosar.org/standards
- Classic Platform specs: *SWS CryptoServiceManager*, *SWS CryptoInterface*, *SWS SecureOnboardCommunication*, *SWS KeyManager*, *SWS IntrusionDetectionSystemManager*
- Adaptive Platform specs: *SWS Cryptography*, *SWS IdentityAndAccessManagement*, *SWS UpdateAndConfigManagement*
