# Linux security

Linux runs gateways, telematics units, infotainment (Automotive Grade Linux, Android's kernel, Yocto-based systems), Qualcomm and Raspberry Pi boards. Its security comes from **layers**: secure boot at the bottom, then kernel hardening, isolation and mandatory access control, with least-privilege services on top.

![Linux security layers](Linux_Security_Layers.png)

## Access control

| Mechanism | Granularity | Example |
|---|---|---|
| **DAC** (users, groups, `rwx`) | per file, per user | `chmod 640 /etc/app.conf`, service runs as user `app` |
| **Capabilities** | per process (about 40 privileges) | give `CAP_NET_BIND_SERVICE` instead of root: `setcap cap_net_bind_service+ep ./server` |
| **SELinux** (labels, type enforcement) | per process domain ↔ object type | Android, RHEL, Qualcomm Linux. `ps -Z`, `ls -Z`, `audit2allow` |
| **AppArmor** (path-based profiles) | per program | Ubuntu, Debian, Raspberry Pi OS. `aa-status`, `aa-genprof` |
| **Smack** | simple labels | Some automotive and Tizen systems |
| **Landlock** | process restricts itself (unprivileged) | Sandboxing a parser inside an application |
| **seccomp-bpf** | per syscall | Allow only `read/write/exit` in a decoder process |

## Isolation: what a container really is

| Namespace | Isolates | | cgroup v2 controller | Limits |
|---|---|---|---|---|
| `pid` | process IDs | | `cpu` | CPU time |
| `net` | interfaces, routes, firewall | | `memory` | RAM (OOM inside the group) |
| `mnt` | mount table | | `pids` | fork bombs |
| `user` | UID mapping (root inside, nobody outside) | | `io` | disk bandwidth |
| `uts`, `ipc`, `cgroup`, `time` | hostname, SysV IPC, cgroup view, clocks | | | |

A container = namespaces + cgroups + seccomp profile + LSM profile + a read-only image.

## Integrity and boot

| Stage | Protection | Tools |
|---|---|---|
| ROM → bootloader | SoC secure boot (fused key hash) | Vendor tools (e.g. Qualcomm SecTools, NXP HAB/AHAB) |
| Bootloader → kernel | U-Boot verified boot (signed FIT) or UEFI Secure Boot (signed UKI) | `mkimage -k`, `sbsign`, systemd-boot |
| Kernel → root filesystem | **dm-verity** (hash tree, read-only) or encrypted rootfs (LUKS, key sealed in a TPM/TEE) | `veritysetup`, `cryptsetup`, `systemd-cryptenroll` |
| Files at run time | **IMA** measure/appraise, **EVM** protects security xattrs | `ima_policy`, `evmctl` |
| Remote proof | Measured boot into TPM PCRs → attestation | `tpm2-tools`, Keylime |
| Kernel modules | Module signing + `lockdown=integrity` | `CONFIG_MODULE_SIG_FORCE` |

## Kernel hardening quick list

KASLR · SMEP/SMAP (x86) or PAN/PXN (Arm) · stack protector · `FORTIFY_SOURCE` · `STRICT_KERNEL_RWX` · CFI / shadow call stack (Clang) · `init_on_alloc=1` · `kptr_restrict=2` · `dmesg_restrict=1` · `unprivileged_bpf_disabled=1` · disable unused protocols and filesystems · Kernel Self-Protection Project recommendations.

## Design example: hardened gateway ECU on embedded Linux

```
Yocto image, A/B partitions, both dm-verity protected, signed with the OEM key
  ├─ systemd: each service in its own user, ProtectSystem=strict, NoNewPrivileges, SystemCallFilter
  ├─ can-gateway (CAP_NET_RAW only) ─ filters CAN IDs between domains
  ├─ doip-server (no root, AppArmor/SELinux profile) ─ TLS to the tester, UDS 0x29 auth
  ├─ update-agent (RAUC/SWUpdate) ─ only accepts signed bundles, anti-rollback counter
  └─ nftables default-drop, auditd → remote log, no shell or debug ports in production
```

## Hands-on

- **[Build a Linux image from scratch for Raspberry Pi 4](Build-Linux-Image-Raspberry-Pi-4.md)**: Buildroot, flashing, boot flow step by step, boot-time lab (quiet, early initramfs).
- **[Ways to build Linux](Ways-to-Build-Linux.md)**: why a build system, Yocto vs Buildroot vs Debian image builders vs immutable OS, comparison tables, Yocto on the Pi 4, security checklist.
- **[How the Linux kernel works](Linux-Kernel-Architecture.md)**: architecture, subsystems, boot and initialisation code flow (`start_kernel` → `rest_init` → PID 1), and the components needed to design a minimal kernel.
- **[Linux kernel QEMU lab](Linux-Kernel-QEMU-Lab.md)**: build a ~1 MB kernel, boot it in QEMU, explore it with BusyBox, load your own module, and follow the boot with GDB (all tested). Scripts in [kernel-qemu-lab/](kernel-qemu-lab/).
- **[Home Lab guide 2](../../01_Home-Lab/02-Raspberry-Pi-Linux.md)**: install, measure with Lynis, harden 10 controls, check each one, seccomp example.
- [Dragon Q6A feature verification](../../02_Development-Boards/Dragon-Q6A-QCS6490/Secure-Boot-and-APDP/Feature-Verification.md): `verify_security.sh` checks many of these settings automatically.
- [Coding Rules](../../10_Coding-Rules/) for the C code that runs on top.

## References

- Kernel admin guide: LSM, SELinux, AppArmor, Landlock: https://docs.kernel.org/admin-guide/LSM/
- Kernel Self-Protection Project: https://kspp.github.io/
- dm-verity: https://docs.kernel.org/admin-guide/device-mapper/verity.html
- IMA/EVM (Linux Integrity Subsystem): https://ima-doc.readthedocs.io/
- CIS Benchmarks (Debian/Ubuntu): https://www.cisecurity.org/cis-benchmarks
