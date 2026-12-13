# Trusted Execution Environments (TEE)

A **TEE** is an isolated environment on the main processor where sensitive code and keys run, protected from the rich OS (Linux, Android, QNX), even if that OS is fully compromised. On Arm application processors this is **TrustZone**. Other CPU families use enclaves (SGX) or confidential VMs (SEV-SNP, TDX, Arm CCA).

![TEE / TrustZone architecture](TEE_TrustZone_Architecture.png)

## Arm TrustZone-A in detail

| Element | Role |
|---|---|
| **NS bit** | Every memory and peripheral access carries a secure/non-secure tag |
| **Exception levels** | EL0 apps, EL1 OS, EL2 hypervisor, **EL3 secure monitor**. Secure world has S-EL0 (TAs), S-EL1 (trusted OS), S-EL2 (Armv8.4+) |
| **SMC instruction** | The only door between worlds: normal world calls `SMC` → EL3 monitor switches context |
| **TZASC / TZPC / TZMA** | Memory and peripheral firewalls: secure DRAM regions, secure-only crypto engines, fuses, RPMB |
| **Hardware unique key (HUK)** | Fused per-device key, readable only by the secure world. Root for secure storage. |
| **Secure boot** | Ensures the monitor and trusted OS are genuine before they get these powers |

## How an app uses the TEE (GlobalPlatform APIs)

```c
/* Normal world: Client API (libteec) */
TEEC_InitializeContext(NULL, &ctx);
TEEC_OpenSession(&ctx, &sess, &ta_uuid, TEEC_LOGIN_PUBLIC, NULL, NULL, &origin);
op.paramTypes = TEEC_PARAM_TYPES(TEEC_MEMREF_TEMP_INPUT, TEEC_MEMREF_TEMP_OUTPUT, TEEC_NONE, TEEC_NONE);
TEEC_InvokeCommand(&sess, CMD_SIGN, &op, &origin);     /* -> SMC -> trusted OS -> TA */

/* Secure world: Internal Core API, inside the TA */
TEE_Result TA_InvokeCommandEntryPoint(void *s, uint32_t cmd, uint32_t types, TEE_Param p[4]) {
    /* check 'types' first! then use TEE_OpenPersistentObject, TEE_AsymmetricSignDigest ... */
}
```

## TEE technologies compared

| Technology | Isolation unit | Who is trusted | Typical use |
|---|---|---|---|
| Arm TrustZone-A + OP-TEE / QTEE / Trusty / Kinibi | Secure world on the same SoC | SoC vendor + TEE OS + TAs | Phones, cars, IoT: keys, DRM, biometrics, payments |
| Arm **TrustZone-M** (Cortex-M23/M33/M55) | Secure/non-secure MCU partitions | Secure firmware (TF-M) | MCUs: PSA Certified, secure storage |
| Intel **SGX** | Enclave in a user process | CPU + enclave code | Servers (deprecated on client CPUs) |
| AMD **SEV-SNP** / Intel **TDX** | Whole encrypted VM | CPU firmware | Confidential cloud computing |
| Arm **CCA** (Armv9) | Realms managed by RMM | CPU + RMM | Confidential VMs on Arm |
| Separate secure element / HSM | Different chip or core | Chip vendor | Highest key protection (StrongBox, automotive HSM, eSIM) |

## Threats and design rules

| Threat | Rule |
|---|---|
| TA trusts parameters from the normal world | Validate every `paramTypes` and buffer; copy shared memory before checking (avoid **TOCTOU**) |
| Shared-memory pointers into secure memory | Only accept non-secure buffers; check ranges |
| Rollback to an old, vulnerable TA or TEE OS | Anti-rollback counters (fuses, RPMB) |
| Side channels (cache timing, power) | Constant-time crypto; hardware crypto engines |
| Debug access to secure world | Secure debug disabled by fuses; enable only with a signed debug policy ([APDP](../../Development-Boards/Dragon-Q6A-QCS6490/Secure-Boot-and-APDP/APDP-Debug-Policy-Flow.md)) |
| Too much code in the TEE | Keep the TCB small: only what needs secrets goes in a TA |

## Hands-on

- **[Home Lab guide 4](../../Development-Boards/Home-Lab/04-Raspberry-Pi-OP-TEE.md)**: OP-TEE on a Raspberry Pi 3 or QEMU, `xtest`, your own TA with secure storage.
- [STM32 guide, exercise 10](../../Development-Boards/Home-Lab/07-STM32-Discovery.md): TrustZone-M on U5/L5 kits.
- Compare implementations: [OP-TEE](../OP-TEE/) · [QTEE](../QTEE/) · [HSM](../HSM/).

## References

- Arm TrustZone for Cortex-A: https://developer.arm.com/documentation (search "TrustZone")
- GlobalPlatform TEE specifications (Client API, Internal Core API): https://globalplatform.org/specs-library/
- Trusted Firmware-A and TF-M: https://www.trustedfirmware.org/
- Arm Confidential Compute Architecture: https://www.arm.com/architecture/security-features/arm-confidential-compute-architecture
