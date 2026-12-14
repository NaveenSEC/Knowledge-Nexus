# Anti-rollback: where the counter lives and how it is updated safely

[← Secure flashing](README.md) · [Learnings from OEMs and Tier-1s](OEM-Tier1-Learnings.md) · [Regulations mapping](../Security-Concepts/Regulations-Mapping.md)

> [!WARNING]
> **Heads-up: how this content was made.** Written from **public sources** (Android AVB README, TF-A and TF-M/MCUboot source and design docs, NXP application notes and community answers, TI documentation, TCG TPM 2.0 spec) **with the help of Claude** (Anthropic's AI assistant), 14 Dec 2026. Fuse maps, register names and exact counter layouts of specific chips are under NDA and are **not** included: use the placeholders here and fill details from your licensed documents privately. ⛔ marks irreversible operations.

## 1. Two numbers, never mix them up

| | Functional version | Security version (SVN / rollback index / security counter) |
|---|---|---|
| Example | 4.12.3 | 7 |
| Who sets it | Release management | Security team, **only when a vulnerability is fixed** |
| Goes up | Every release | Rarely (each increment burns a resource on OTP-based counters) |
| Checked by | Tester / dependency check | Boot ROM / FBL / HSM **every boot and every flash** |
| Stored in image | Header, DID F189 / F195 | **Inside the signed data** (header, certificate extension, TLV, vbmeta) |
| Stored in device | Data flash (informational) | **Monotonic, tamper-resistant storage** (this page) |

Rule: `accept image ⇔ signature OK AND image.SVN ≥ device.counter`. After the new image is proven good, `device.counter := image.SVN` (never decreases).

Why not use the functional version as SVN? Zephyr found a concrete failure: building the TF-M security counter from the image version broke counter updates once the version passed 0.0.1024, so the counter is now set explicitly. OTP counters have a hard ceiling; spend increments only on security fixes.

## 2. The complete check-and-commit flow

```mermaid
flowchart TB
    A([Boot or flash request]) --> B["Read image header from flash<br/>(SVN is inside signed data)"]
    B --> C{"Signature valid?<br/>(HSM / ROM verifies)"}
    C -- no --> F1["Reject: keep old image / stay in FBL<br/>log security event"]
    C -- yes --> D["Read device counter<br/>(OTP / RPMB / HSM NVM / TPM)"]
    D --> D2{"Counter storage readable<br/>and consistent? (CRC, copies agree)"}
    D2 -- no --> F2["Fail SECURE: treat counter as MAX<br/>or enter recovery, never as 0"]
    D2 -- yes --> E{"image.SVN ≥ counter?"}
    E -- no --> F3["Reject: rollback attempt<br/>(DTC / IdsM event)"]
    E -- yes --> G["Boot / program image<br/>(counter NOT yet changed)"]
    G --> H{"Commit policy satisfied?<br/>e.g. booted OK, A/B slot marked successful,<br/>health check passed, OTA master confirms"}
    H -- not yet --> I["Run 'trial' boot,<br/>old slot still bootable"]
    H -- yes --> J{"image.SVN > counter?"}
    J -- no --> K([Done, no write])
    J -- yes --> L["Increment counter to image.SVN<br/>(power-fail-safe write, §5)"]
    L --> M["Read back + verify, then<br/>old images with lower SVN are dead"]
    M --> K
```

Three commit policies you will meet:

| Policy | When the counter is raised | Used by | Risk |
|---|---|---|---|
| **On verify** | Immediately when a higher-SVN image verifies | TF-A TBBR: the authentication module calls `plat_set_nv_ctr` when the certificate counter is higher | If the new image does not boot, no way back |
| **On successful boot** | After the slot is marked good | Android AVB (A/B), MCUboot swap with confirm, many OTA designs | Window where both versions are accepted |
| **On explicit command** | Backend / OTA master / tester sends "commit" (e.g. a routine) | Vehicle OTA campaigns that commit all ECUs together | Must authenticate the command; must not be forgettable |

## 3. Where the counter physically lives (overview)

```mermaid
flowchart LR
    subgraph SOC["Inside the chip"]
        OTP["OTP / eFuse<br/>thermometer bits<br/>(ROM-checked)"]
        HSMNV["HSM-private flash / data flash<br/>(monotonic counter records)"]
        SECEE["Secure-enclave fuses<br/>(e.g. i.MX 8 SECO)"]
        NVREG["NV-counter peripheral<br/>(Arm TBBR reference)"]
    end
    subgraph EXT["Outside the chip, cryptographically bound"]
        RPMB["eMMC / UFS RPMB<br/>(HMAC key + write counter)"]
        TPM["Discrete TPM 2.0<br/>NV counter index"]
        SE["Secure element<br/>(monotonic counter object)"]
    end
    ROM["Boot ROM"] --> OTP
    FBL["FBL / boot manager"] --> HSMNV
    TEE["TEE (OP-TEE / QTEE)"] --> RPMB
    TEE --> OTP
    UEFI["UEFI / Linux boot"] --> TPM
```

| Storage | Where physically | Tamper property | Update granularity / limit | Power-fail behaviour | Typical users |
|---|---|---|---|---|---|
| **OTP / eFuse thermometer** | Fuse array in the SoC | Bits can only go 0→1, physically | 1 fuse bit per increment; e.g. 16–64 bits → 16–64 increments ⛔ | Each bit is atomic; partially blown bit = read-margin issue, re-blow | Boot ROMs: Qualcomm QFPROM anti-rollback fields, NXP i.MX RT `SEC_FW_VER` OTP words, NVIDIA, TI |
| **Secure-enclave fuses** | Fuses written only by the enclave firmware | Only the enclave can blow them | Few increments | Enclave handles it | NXP i.MX 8 SECO monotonic counter |
| **HSM monotonic counter** | HSM-private NVM (data flash / EEPROM emulation) | Host can't write HSM memory; HSM firmware only increments | Large (wear-levelled), e.g. NXP HSE: 16 × 64-bit counters | HSM firmware design (dual copy) | Automotive MCUs: NXP S32K3/S32G HSE, Infineon AURIX HSM, Renesas ICU-M, ST Stellar HSM |
| **RPMB** | Separate partition in eMMC / UFS | Writes need HMAC-SHA256 with a device-unique key; flash keeps a write counter to stop replay | Large | Single authenticated write is atomic in the device | Android + OP-TEE: AVB rollback indexes via the AVB TA; QTEE |
| **TPM 2.0 NV counter** | NV index of type counter in a discrete or firmware TPM | `TPM2_NV_Increment` only; 64-bit; policy-controlled | Large (TPM endurance) | TPM is transactional | PC/server, Linux measured boot, some HPCs |
| **Plain flash + MAC** | Normal data flash, record MAC'd with a device key | Only detects change; **an attacker can restore an old valid record** unless something monotonic anchors it | Large | Needs dual copy | Cost-down MCUs without HSM (weak; see §7) |
| **Previous image as reference** | Active image header | Compare new SVN with active image's SVN | – | – | MCUboot without HW counters (protects against downgrade during update only, not against direct flash write) |

## 4. Each mechanism in detail

### 4.1 OTP / eFuse "thermometer" counter

Fuses can't be cleared, so a counter is coded as the **number of blown bits** (unary / thermometer code), not as a binary number (binary would need clearing bits).

```text
Fuse word (32 bits), counter = number of 1s from LSB
SVN 0 : 0000 0000 0000 0000 0000 0000 0000 0000
SVN 1 : 0000 0000 0000 0000 0000 0000 0000 0001
SVN 3 : 0000 0000 0000 0000 0000 0000 0000 0111
SVN 32: 1111 1111 1111 1111 1111 1111 1111 1111   ← maximum, no more updates possible
```

```c
/* Read: count consecutive ones; tolerate a stuck/partial bit by using popcount
 * and requiring the pattern to be contiguous (fail secure if it is not). */
static int otp_ctr_read(uint32_t raw, uint32_t *svn)
{
    uint32_t n = (uint32_t)__builtin_popcount(raw);
    uint32_t expect = (n == 32u) ? 0xFFFFFFFFu : ((1u << n) - 1u);
    if (raw != expect) { return -1; }   /* non-contiguous: tamper or bad blow → fail secure */
    *svn = n;
    return 0;
}
/* Increment to target: blow bits n .. target-1 (⛔ irreversible), then re-read and compare. */
```

Facts and design points:

- **Who may blow:** usually only boot ROM, XBL/secure monitor, or the TEE (on Qualcomm the QFPROM anti-rollback fields are managed by secure-world code; on i.MX 8 only the SECO can blow its monotonic-counter fuses).
- **Per image or per group:** chips have several fields (e.g. one for boot loaders, one for TEE, one for the hypervisor/OS). The signed image metadata names which field it is checked against (Qualcomm puts an anti-rollback version in the image's signed metadata since the v2 design).
- **Limit:** with N fuse bits you have N security updates over the vehicle's life (15+ years). Plan SVN increments as a budget.
- **Programming voltage / timing:** fuse blowing needs stable supply; brown-out during blow can leave a weakly blown bit → design must re-read and re-blow, and ROM must treat odd patterns as "fail secure".
- ⛔ **Test on unfused / development parts first.** A wrong blow can make every existing image un-bootable.

### 4.2 RPMB (Replay Protected Memory Block)

```mermaid
sequenceDiagram
    participant TA as TEE (e.g. AVB TA in OP-TEE)
    participant DRV as Normal-world eMMC/UFS driver (untrusted transport)
    participant DEV as eMMC / UFS RPMB
    Note over TA,DEV: One-time: program the RPMB authentication key ⛔ (cannot be changed afterwards)
    TA->>DRV: Read write-counter request (nonce)
    DRV->>DEV: forward
    DEV-->>TA: write counter = W, nonce, HMAC
    TA->>TA: Verify HMAC (key derived inside TEE from HW unique key)
    TA->>DRV: Write frame: data(rollback_index[n]=8), address, W, HMAC(key, frame)
    DRV->>DEV: forward
    DEV->>DEV: Check HMAC + W == internal counter, write data, W := W+1
    TA->>DRV: Read result (nonce) → verify HMAC → success
```

- The normal world only **transports** frames: it can't forge them (no key) and can't replay old ones (the device's write counter only goes up).
- The RPMB key is **programmed once** ⛔. Program it in a controlled factory step from a key derived inside the TEE; a board where someone else programmed the key first is lost for RPMB.
- AVB: each vbmeta carries `rollback_index`; the device stores the last seen value per **rollback index location** in tamper-evident storage; on A/B devices the stored value is raised only after the slot is marked successful (AVB "Updating Stored Rollback Indexes").
- RPMB data survives a factory reset of the normal partitions; erase rules belong in your service process.

### 4.3 HSM monotonic counters in protected data flash (automotive MCUs)

This is the usual answer in ECUs. The counter is a **record in flash that only HSM firmware can write**, protected by the HSM's memory firewall.

Public example, NXP HSE (S32K3 / S32G): 16 counters, each 64 bits, configurable split into a **rollover-protection (RP)** part kept in NVM and a **volatile (VC)** part in RAM. If RP takes all 64 bits, every update is written to NVM; NXP support estimated about 51.2 million updates per counter in that configuration. For anti-rollback you want RP = full width (every value persistent).

Typical internal layout (generic, illustrative):

```c
/* One counter record in HSM-private data flash. Two slots (A/B) per counter. */
typedef struct {
    uint32_t magic;      /* 0x4D435452 "MCTR": slot is initialised          */
    uint32_t seq;        /* incremented on every write; newest slot wins    */
    uint64_t value;      /* the monotonic counter value (SVN)               */
    uint32_t inv_value_lo; /* ~value (low 32): detects bit flips / partial   */
    uint32_t crc32;      /* over magic..inv_value_lo                        */
    uint8_t  mac[16];    /* optional: CMAC with HSM-internal key            */
} mctr_record_t;         /* pad to flash write granularity (e.g. 32/64 B)   */
```

Why each field:

| Field | Purpose |
|---|---|
| `magic` | Distinguish erased flash (0xFF…) from a written record |
| `seq` | Two copies: newest valid one wins; lets you write the new copy without destroying the old |
| `value` + inverse | Detects partial programming and single bit errors (ECC usually also present) |
| `crc32` | Detects torn writes |
| `mac` | Detects modification if an attacker reaches the flash (e.g. via an external programmer on an unprotected part) |

### 4.4 TF-A (Arm Trusted Board Boot)

- Two platform counters: **Trusted FW NV counter** and **Non-Trusted FW NV counter**; each X.509 certificate carries a counter value in an extension (OID) and the chain-of-trust descriptor says which platform counter it is checked against.
- Platform hooks: `plat_get_nv_ctr(cookie, &val)` and `plat_set_nv_ctr(cookie, val)` (or `plat_set_nv_ctr2`). The cookie is the OID.
- Rule in the authentication module: certificate counter **lower** than platform → reject; **higher** → update the platform counter. The trusted counter is only updated from a certificate signed with the root-of-trust key.
- On Arm reference platforms these counters are read-only registers; on CryptoCell-based platforms they map to CryptoCell OTP software-version counters. Your platform port decides where they live (OTP, TEE-managed RPMB, …).

### 4.5 TF-M / MCUboot (Cortex-M)

- Signing script adds a **security counter TLV** in the **protected** part of the TLV trailer (covered by the signature).
- With hardware rollback protection enabled (`MCUBOOT_HW_ROLLBACK_PROT`), the platform must store the counter "in a robust and secure way": MCUboot calls `boot_nv_security_counter_init`, `…_get`, `…_update`.
- TF-M backs these with **NV counters** (`tfm_plat_nv_counters.h`), commonly OTP-based.
- Rules from the TF-M design: normal boot accepts an image whose counter is ≥ the stored value; on upgrade the stored value is updated when the new image becomes active.
- Software-only variants exist: TI's SimpleLink MCUboot keeps the monotonic counter in a reserved **last 2 KB flash sector** of the MCUboot region. That only works if that sector is write-protected from the application.

### 4.6 TPM 2.0 NV counter

- `TPM2_NV_DefineSpace` with attribute `TPM_NT_COUNTER` → 64-bit counter that can only be incremented (`TPM2_NV_Increment`); first increment initialises it to the highest value the TPM has ever used for any counter, so deleting and re-creating doesn't reset it.
- Bind write authority with a policy (e.g. PCRs of the boot loader), so only the genuine boot loader can increment.

## 5. Power-loss-safe counter update (the hard part)

The counter must never **decrease** and never become **unreadable**, even if power is cut at any instruction.

```mermaid
sequenceDiagram
    participant F as HSM firmware
    participant A as Slot A (current, seq=41, value=6)
    participant B as Slot B (older, seq=40)
    F->>F: target = 7 (> 6), check
    F->>B: Erase slot B sector (A still valid)
    Note over B: power cut here → A (6) still valid → OK
    F->>B: Program {seq=42, value=7, ~value, crc, mac}
    Note over B: power cut here → B fails CRC → A (6) used → OK, retry later
    F->>B: Read back + verify CRC/MAC
    F->>F: From now on newest valid = B (seq 42, value 7)
    Note over A: A is kept as fallback copy until next update
```

Read rule at boot: read both slots → keep those with valid magic/CRC/MAC → pick highest `seq` → `value`. If **neither** is valid → **fail secure** (enter recovery, request backend, or assume maximum), never assume 0.

Additional rules:

- Never erase the newest copy before the new one is verified.
- Program in the flash's natural write unit; check ECC errors.
- Limit write frequency: only on SVN changes (rare), so wear is not an issue for anti-rollback; it is for usage counters.
- Make the "increment" API **increment-only** in HSM firmware: `set(value)` must reject `value < current`.

## 6. Where the SVN lives in the image (by ecosystem)

| Ecosystem | SVN field | Covered by signature? |
|---|---|---|
| Classic automotive FBL | Logical-block header / signed metadata | Must be: sign header + data |
| Android AVB | `rollback_index` + `rollback_index_location` in vbmeta | Yes |
| TF-A | X.509 extension (NV counter OID) in key/content certificates | Yes |
| MCUboot / TF-M | Security-counter TLV in protected TLV area | Yes (protected TLV) |
| Qualcomm | Anti-rollback version in signed image metadata (hash segment) | Yes |
| UEFI | Capsule `LowestSupportedVersion` / SVN in firmware descriptor | Yes (capsule signature) |
| Uptane (OTA) | Targets metadata + ECU version reports; directors refuse old images | Yes (metadata) |

## 7. Attacks on anti-rollback and mitigations

| Attack | How | Mitigation |
|---|---|---|
| Direct flash rewrite of old image | External programmer / unprotected flash region | Secure boot checks SVN **every boot**, not only during flashing |
| Restore old counter record | Copy back an old (validly MACed) record | Monotonic anchor: OTP, RPMB write counter, HSM-private flash the host can't write |
| SVN not signed | Change header version byte | SVN inside signed data |
| Glitch the comparison | Voltage/EM fault on `if (svn >= ctr)` | Double compare, complementary encodings, random delay ([countermeasures](../../18_SoC-Hardware-Attacks/04-Countermeasures-and-Lab.md)) |
| Glitch / brown-out the counter write | Cut power during update to keep the old value | Accept: old value stays → only risk is old image remains bootable until retry; ensure retry on every boot |
| Erase counter storage | Erase the data flash sector | Fail secure on "no valid record", not "counter = 0" |
| TOCTOU | Swap image after check (CVE-2024-45555 class) | Verify and execute from the same protected copy; lock memory after verification |
| Counter exhaustion | Attacker triggers many increments (OTP) | Only signed images with higher SVN can increment; budget increments |
| Commit never happens | Device kept on trial boot to keep old image bootable | Time/boot-count limit on trial state; backend monitors versions |

## 8. Design checklist

- [ ] SVN separate from functional version; documented increment policy (who decides, budget for OTP)
- [ ] SVN inside signed data for every image type (FBL, app, calibration if security-relevant, HSM firmware)
- [ ] Counter storage chosen per image: OTP for ROM-checked stages, HSM NVM/RPMB for later stages
- [ ] Commit policy defined and tested (on verify / on successful boot / on command)
- [ ] Power-cut tests at every step of the counter update
- [ ] Fail-secure behaviour when the counter can't be read
- [ ] Glitch-hardened comparison
- [ ] Production: counters initialised and locked; RPMB key programmed ⛔; fuse steps reviewed ⛔
- [ ] Field: process to handle a bad SVN release (you can't go back: the fix is a newer image with the same or higher SVN)

## References

- [Android Verified Boot 2.0 README (rollback protection, tamper-evident storage)](https://android.googlesource.com/platform/external/avb/+/refs/heads/master/README.md)
- [TF-M: Rollback protection in TF-M secure boot](https://trustedfirmware-m.readthedocs.io/en/latest/design_docs/booting/secure_boot_rollback_protection.html)
- TF-A: Trusted Board Boot / `plat_get_nv_ctr`, `plat_set_nv_ctr` (porting guide, trustedfirmware-a.readthedocs.io)
- MCUboot `bootutil` security counter interface (`MCUBOOT_HW_ROLLBACK_PROT`)
- NXP AN14105 (i.MX 8 SECO monotonic counter in fuses), AN14915 (i.MX RT700 anti-rollback OTP), HSE monotonic counters (NXP community)
- TCG TPM 2.0 Library, Part 3: `TPM2_NV_Increment`
- [Zephyr commit splitting the TF-M security counter from the version](https://pigweed.googlesource.com/third_party/github/zephyrproject-rtos/zephyr/+/cd03667a5dd5152159286ae89f3580b2dfc04012)
