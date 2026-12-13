# QNX

QNX Neutrino is a POSIX **microkernel real-time operating system** (BlackBerry QNX), used in digital cockpits, infotainment, ADAS domain controllers, industrial and medical systems. **QNX SDP 8.0** is the current release, free for non-commercial use through *QNX Everywhere*.

![QNX architecture](QNX_Architecture.png)

## Core concepts

| Concept | What it means | Why it matters for security and safety |
|---|---|---|
| **Microkernel** (`procnto`) | Only scheduling, IPC, timers, interrupts and memory management run in kernel mode. Drivers, filesystems and the network stack are normal processes. | A bug in a driver can't corrupt the kernel. The driver is killed and restarted. The trusted computing base is small. |
| **Message passing** | `MsgSend()` (client blocks) → `MsgReceive()` (server gets it) → `MsgReply()` (client unblocks). **Pulses** are small non-blocking notifications. | Every service boundary is an explicit, checkable channel. Priority inheritance prevents priority inversion. |
| **Resource managers** | Processes that register a path (`/dev/ser1`, `/net/...`) and handle `open/read/write` messages | Access control can be enforced per path and per client |
| **Path space** | All resources, local or across the network (Qnet), appear in one namespace | Easy to audit what each process can reach |
| **Real-time scheduling** | Priority-based, preemptive; FIFO, round-robin, sporadic; adaptive partitioning | Guaranteed CPU budget for safety tasks even under attack (DoS isolation) |
| **IFS boot image** | IPL → startup code → image filesystem with `procnto` and early drivers | The boot image is what secure boot verifies |

## Security features (QNX 7.1 / 8.0)

| Feature | What it does | How to try it |
|---|---|---|
| **Security policies (`secpol`)** | Every process runs as a *type*. A compiled policy says which types may attach to which channels, use which abilities and hold which path permissions. Mandatory access control, the QNX equivalent of SELinux. | Write a policy, `secpolcompile`, boot with it; see the `secpol` docs |
| **Process abilities** | Root is split into fine-grained abilities (`PROCMGR_AID_*`: map physical memory, change priority, spawn setuid ...). A process can drop the ones it doesn't need with `procmgr_ability()`. | Drop everything after start-up; show a privileged call failing |
| **pathtrust** | Only executables on trusted, integrity-protected filesystems may run | Mark the image filesystem trusted, try to run a copied binary from `/tmp` |
| **Exploit mitigations** | ASLR, stack protection, RELRO, non-executable stacks/heaps | `use -i` / `readelf` on binaries |
| **Integrity** | Secure boot of IPL + IFS (SoC root of trust), signed/verified filesystems (QTD, the QNX trusted disk) | Platform-specific BSP docs |
| **Encrypted filesystems** | Per-domain encryption on QNX6 filesystems | `mkqnx6fs` with encryption options |
| **QNX Hypervisor** | Runs QNX, Linux and Android guests with spatial/temporal isolation; mixed criticality (cluster + infotainment on one SoC) | Free in QNX Everywhere; Raspberry Pi 4 image with a QNX guest and a Linux guest |

## Design example: digital cockpit on one SoC

```
┌──────────────────────────── QNX Hypervisor ────────────────────────────┐
│  QNX guest (ASIL B)                  │  Android Automotive guest (QM)   │
│  instrument cluster, rear camera,    │  infotainment, apps, maps        │
│  safety monitor                      │                                  │
│  secpol: cluster may not open net    │  SELinux, app sandbox, AVB       │
└───────────────┬──────────────────────┴─────────────────┬────────────────┘
          virtio devices, shared memory (narrow, validated) │
                 SoC secure boot · TEE (QTEE) · HSM for keys
```
Security design rules: keep the safety guest's interface to the infotainment guest **small and validated**; give the cluster's processes only the abilities they need; boot both guests through verified images; route CAN/Ethernet through a gateway service that filters messages.

## Hands-on

- **[Build a QNX image from scratch for Raspberry Pi 4 Model B](Build-QNX-Image-Raspberry-Pi-4.md)**: custom target image (full SD image) and BSP route (IFS + buildfile + `mkifs`), flashing, first boot, customising, and [how the IFS works](Build-QNX-Image-Raspberry-Pi-4.md#c7-how-the-ifs-works) in QNX's six boot steps.
- **[QNX boot sequence in 20 steps](QNX-Boot-Sequence.md)**: reset vector to HMI, with a table showing how to verify each step on the Raspberry Pi 4 and the equivalent stage on the Dragon Q6A.
- **[QNX in 2026: latest status (PDF)](QNX-Latest-2026.pdf)**: SDP 8.0.5, OS for Safety 8.0, Hypervisor for Safety 8.0, Alloy Kore, security features, Rust, 2026 timeline, with sources.
- **[QNX source: open vs closed](QNX-Source-Availability.md)**: table of 21 components marked open source, source available (BSP) or closed, with where to get each.
- **[Learn QNX internals step by step](Learn-QNX-Internals.md)**: Track A studies and changes the BSP (startup, drivers, your own resource manager); Track B learns the closed parts from docs, headers, experiments (message passing, priority inheritance) and kernel tracing.
- **[QNX command reference](QNX-Commands.md)**: 90 commands with expected output: system, processes, scheduling, IFS, logs/tracing, devices, network, expert tools and a security audit (secpol, abilities, pathtrust, QTD).
- **[Lab: split the IFS and measure the boot time](IFS-Split-Boot-Time-Lab.md)**: primary + secondary IFS with `mount_ifs`, boot markers, laptop timing script, results table.

- **[Home Lab guide 3: QNX 8.0 on a Raspberry Pi](../../01_Home-Lab/03-Raspberry-Pi-QNX.md)**: boot, explore `pidin`, kill and restart drivers, message-passing server/client.
- Build [ProgramC](../../08_ProgramC/) for QNX with `qcc -Vgcc_ntoaarch64le`: it's portable C17.

## Checklist for a QNX security review

- [ ] Secure boot enabled for IPL and IFS; images signed in CI
- [ ] A `secpol` policy is in force; no process runs with unrestricted root
- [ ] Each process drops unneeded abilities after initialisation
- [ ] pathtrust on; writable filesystems are non-executable
- [ ] Network services (`io-sock`, `sshd`, `qconn`) minimised. **`qconn` must not be in production images.**
- [ ] Hypervisor guest interfaces reviewed and fuzzed

## Related

[Linux](../Linux/) (compare monolithic vs microkernel) · [AUTOSAR](../AUTOSAR/) · [TEE](../../04_Hardware-Security-Module/TEE/) · [Home Lab](../../01_Home-Lab/)

## References

- QNX SDP 8.0 documentation: https://www.qnx.com/developers/docs/
- QNX Everywhere (free non-commercial licence, Raspberry Pi images): https://www.qnx.com/developers/docs/qnxeverywhere/
- QNX developer blog (samples, hypervisor on Pi): https://devblog.qnx.com/
