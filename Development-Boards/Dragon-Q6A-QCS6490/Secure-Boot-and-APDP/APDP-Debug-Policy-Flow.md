# APDP debug policy flow on the QCS6490 (Dragon Q6A)

[← Secure Boot and APDP](README.md)

![APDP flow](APDP_Flow.png)

## What APDP is

After [Stage 2 secure boot](Secure-Boot-Flow.md#2-qcs6490-fuses-that-matter), the debug-disable fuses close JTAG, secure crash dumps and QTEE logs. That is right for production, but engineers still need to analyse a field return or a crash.

**APDP** (application processor debug policy) is the answer. It is a small image, `apdp.mbn`, that:

- is **signed** with the same OEM chain as your boot images, so only you can make one;
- is **bound to one chip's serial number** (and to your OEM and product IDs), so it is useless on any other device;
- lists **which** debug features to open, and nothing more;
- lives in its own `apdp` partition, so you add or remove it without touching the boot images or the fuses.

Fuses say "debug closed for every device". APDP says "debug open for this one device, for these features".

## What it can open

From Qualcomm's public "Debug Qualcomm TEE and secure devices" page:

| Feature | SecTools flag (example) | Use |
|---|---|---|
| JTAG / invasive debug | part of `--all-flags` | Halt cores, step code, read memory |
| QTEE (TZ) diag logs | `--logs` (QCS6490/QCS5430) | Read secure-world logs |
| Full crash dumps | `--nonsecure-crash-dumps` | Stage 2 RAM dumps of apps and subsystems |
| Encrypted minidumps | `--apps-encrypted-mini-dumps`, `--adsp-…`, `--cdsp-…`, `--wlan-…`, `--mpss-…` | Small, encrypted dumps per subsystem |

**Side effect to remember:** when JTAG is opened on the QTEE subsystem, security based on the hardware key is turned off. Secure storage (user data, SFS, RPMB) can become unreadable, and the device may ask for a factory reset. Treat an APDP-enabled device as a debug unit, not a customer unit.

## The flow, step by step

### Step 1: Start from a locked device
Secure boot is fused (Stage 2 `sec.elf`) and debug is closed. Check that JTAG really is closed before you start, so you can see the difference later.

### Step 2: Read the device serial number
On Linux:

```bash
cat /sys/devices/soc0/serial_number
```

You can also take it from the boot log or the Qualcomm tools. Write it in hex.

### Step 3: Approve the request
Decide which device, which flags, why, and for how long. In a company this is a ticket with approval. The signing key for APDP is as powerful as the boot key for that device.

### Step 4: Generate and sign `apdp.mbn`
Qualcomm's public example (replace every ID, serial, key and path with your own):

```bash
$SECTOOLS secure-debug --generate \
  --security-profile <meta>/common/sectoolsv2/kodiak_security_profile.xml \
  --outfile apdp_out.mbn \
  --all-flags \
  --sign --signing-mode LOCAL \
  --oem-id=0x1 --oem-product-id=0xabcd \
  --serial-number=0xabcdabcd \
  --root-certificate=./RSA-OEM-KEYS/qpsa_rootca.cer \
  --ca-certificate=./RSA-OEM-KEYS/qpsa_attestca.cer \
  --ca-key=./RSA-OEM-KEYS/qpsa_attestca.key
```

Prefer the smallest set of flags (for example only `--logs`) over `--all-flags`. Inspect the result before flashing:

```bash
$SECTOOLS secure-image --inspect apdp_out.mbn   # check the exact option with: $SECTOOLS secure-image --help
```

### Step 5: Flash it

```bash
fastboot flash apdp_a apdp_out.mbn
```

If fastboot isn't available on your image, flash the `apdp` entry of `rawprogram*.xml` from EDL (with QDL, or with `edl-ng` on the Dragon Q6A). Check your board's partition table for the exact label (`apdp`, `apdp_a`, `apdp_b`).

### Step 6: Reboot, and the boot chain checks it
During boot the secure world reads the `apdp` partition and checks it:

1. The signature chains up to the **root hash in the fuses**.
2. The OEM ID and product ID match the fuses.
3. The **serial number matches this chip**.

If all three pass, only the listed features open. If any fails (another board, a different key, or a modified file), the policy is ignored and the device stays locked.

### Step 7: Debug
Connect JTAG, or collect the logs and dumps. For QTEE logs in a RAM dump, Qualcomm's crash-dump parser uses `qsee.elf` from the TZ build. Encrypted TZ diag logs need the decryption tools from Qualcomm's knowledge base.

### Step 8: Close debug again
Erase the `apdp` partition (or flash an empty image), reboot, and check that JTAG is closed again. Qualcomm's public page doesn't describe removal; this is the general practice, so confirm it on your own board.

## Compare: three ways debug can be "open"

| State | How | Reversible? | Scope |
|---|---|---|---|
| Unfused development board (Dragon Q6A out of the box, most likely) | No debug-disable fuses blown | n/a | Everything, every board |
| APDP on a fused device | Signed `apdp.mbn` bound to one serial | Yes: remove the partition | Listed features, one board |
| Fuses never blown in production | Mistake | No | Every shipped device, for anyone |

## Security review checklist

- [ ] The APDP signing key is in an HSM, with the same protection as the boot signing key.
- [ ] Every APDP is tied to one serial number; never generate a "wildcard" policy.
- [ ] Flags are the minimum needed; `--all-flags` only with written approval.
- [ ] Each APDP request is logged: device, flags, requester, date and removal date.
- [ ] A device that has had APDP is never sent back to a customer without being re-flashed, checked and, if needed, factory reset.
- [ ] Test: an APDP for serial A, flashed on board B, must **not** open debug.

## Sources

- Qualcomm Dragonwing: [Debug Qualcomm TEE and secure devices](https://dragonwingdocs.qualcomm.com/System/Security/debug-qualcomm-tee-and-secure-devices) (debug policy, `secure-debug` command, `fastboot flash apdp_a`)
- Qualcomm Dragonwing: [Security tools (SecTools v2)](https://dragonwingdocs.qualcomm.com/System/Security/security-tools) (secure debug and debug policy creation)
- Qualcomm Dragonwing: [Set the QFPROM fuses](https://dragonwingdocs.qualcomm.com/System/Security/set-the-qfprom-fuses) (the debug-disable fuses APDP overrides)
- Qualcomm Linux: [Debug using OpenOCD](https://docs.qualcomm.com/bundle/publicresource/80-70029-12/topics/debug_using_openocd.md) (QCS6490 kernel debug over EUD)
- Radxa: [Entering EDL mode](https://docs.radxa.com/en/dragon/q6a/hardware-use/edl)
