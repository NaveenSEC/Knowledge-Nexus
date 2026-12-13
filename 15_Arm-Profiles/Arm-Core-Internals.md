# Arm core internals: how it works, and what to check on your boards

[← Arm profiles](README.md) · Related: [QNX boot sequence](../05_Operating-System/QNX/QNX-Boot-Sequence.md) · [Dragon Q6A](../02_Development-Boards/Dragon-Q6A-QCS6490/README.md) · [STM32 lab](../01_Home-Lab/07-STM32-Discovery.md)

> [!WARNING]
> **Heads-up: how this content was made.** The information here is gathered from **publicly available documents**: vendor and standards documentation, open-source projects and papers, linked in each page's references. It was researched and written **with the help of Claude**, Anthropic's AI assistant. It can contain mistakes or be out of date, so check the linked original sources before you rely on it, especially for hardware steps marked ⛔ and for security decisions.

![Inside an Arm system: software levels, core, cluster, SoC, and the Cortex-M equivalents](Arm_Core_Internals.png)

## Your three boards

| | Raspberry Pi 4 | Dragon Q6A | STM32 B-U585I-IOT02A |
|---|---|---|---|
| Chip | Broadcom BCM2711 | Qualcomm QCS6490 | STM32U585AII6Q |
| Profile / architecture | A-profile, Armv8-A | A-profile, Armv8.2-A | M-profile, Armv8-M Mainline |
| Cores | 4× Cortex-A72 | Kryo 670: 1× A78 prime + 3× A78 + 4× A55 (DynamIQ) | 1× Cortex-M33 with TrustZone, DSP, FPU, up to 160 MHz |
| Memory protection | MMU | MMU | MPU + SAU (TrustZone-M) |
| Memory | 1–8 GB DRAM (by model) | LPDDR DRAM, size by board variant | 2 MB flash + 786 KB SRAM on chip |
| OS in your lab | QNX 8.0 (Pi-1), Linux (Pi-2) | Linux (Ubuntu), Android | Bare metal / RTOS |

Board details and exercises: [Home Lab guide 7](../01_Home-Lab/07-STM32-Discovery.md).

## 1. Architecture, core, SoC

- **Architecture** (Armv8-A): instructions, registers, exception levels, memory model. Software is written against this.
- **Core** (Cortex-A72): one hardware design of that architecture, with its own pipeline, caches and speed.
- **SoC** (BCM2711, QCS6490): the supplier's chip: cores + interconnect + interrupt controller + timers + memory controller + peripherals (+ GPU, NPU, DSP, modem …).

Each core identifies itself in a read-only register:
- **A-profile: `MIDR_EL1`.** Implementer `0x41` = Arm; part `0xD08` = Cortex-A72. Linux shows it in `/proc/cpuinfo`.
- **M-profile: `CPUID` at `0xE000ED00`.** Implementer `0x41` (Arm) and part `0xD21` = Cortex-M33, as on your STM32U585.

## 2. Registers and instruction sets

| | A-profile, AArch64 (Pi 4, Q6A) | M-profile (STM32) |
|---|---|---|
| General registers | 31 × 64-bit `X0`–`X30` (`W0`–`W30` = low 32 bits); `X30` = link register | 13 × 32-bit `R0`–`R12`, `R14` = LR |
| Stack pointer | One `SP` per exception level | Two: `MSP` (main) and `PSP` (process), banked for Secure/Non-secure on Armv8-M |
| Program counter, status | `PC`, `PSTATE` (flags, current EL, interrupt masks) | `PC` (`R15`), `xPSR`, `CONTROL` (privilege, which stack) |
| Vector / FP | 32 × 128-bit `V0`–`V31` (NEON); SVE/SME on Armv9 | FPU `S0`–`S31` on M4F/M33; Helium (MVE) on M55/M85 |
| Instruction sets | A64 (fixed 32-bit); optionally A32/T32 at EL0/EL1 | T32 only (Thumb-2: 16/32-bit mix) |
| Calling convention | AAPCS64: arguments in `X0`–`X7`, result in `X0` | AAPCS: arguments in `R0`–`R3`, result in `R0` |

## 3. Privilege and exceptions

**A-profile: exception levels.**
- EL0 runs applications.
- EL1 runs the kernel (Linux, QNX `procnto`).
- EL2 runs a hypervisor (KVM, QNX Hypervisor, a Qualcomm hypervisor).
- EL3 runs the **secure monitor**: Trusted Firmware-A's BL31 on most SoCs. It switches between the Normal and Secure worlds.

Software moves to a higher level only through an exception: `SVC` (system call), `HVC` (hypervisor call), `SMC` (secure monitor call), an interrupt or a fault. The vector table for each level is at `VBAR_ELx`.

**M-profile: Thread and Handler mode.**
- Code runs in Thread mode, privileged or unprivileged, selected by `CONTROL`.
- Interrupts and faults run in Handler mode, always privileged.
- The vector table address is in `VTOR` (`0xE000ED08`).
- On an exception, the core **pushes R0–R3, R12, LR, PC and xPSR by itself** and loads a special `EXC_RETURN` value into LR. That's why handlers can be normal C functions.

## 4. Interrupts

| | A/R-profile: **GIC** | M-profile: **NVIC** |
|---|---|---|
| Where | A separate block in the SoC: distributor + redistributors (GICv3) + CPU interfaces | Inside the core, at `0xE000E100` |
| Routing | Any interrupt to any core (affinity), groups for the Secure and Non-secure worlds | One core; priorities with preemption |
| Types | SGI (core-to-core), PPI (per core, e.g. the timer), SPI (shared peripherals), LPI (message-based, GICv3) | System exceptions (Reset, NMI, HardFault, SVC, PendSV, SysTick) + external IRQs |
| Pi 4 / Q6A / STM32 | BCM2711 uses a GIC-400 (GICv2); QCS6490: GICv3 expected (check `dmesg`) | 1–240 IRQs (M4), up to 480 (M33) |

## 5. Memory: MMU, MPU, caches, ordering

- **MMU (A-profile):** virtual addresses are translated through page tables. `TTBR0_EL1` holds the user half and `TTBR1_EL1` the kernel half; `TCR_EL1` sets the layout. The **TLB** caches translations. A hypervisor adds **stage 2** translation (`VTTBR_EL2`), so each guest's "physical" address is translated again.
- **MPU (R/M-profile):** 8–16 regions, each with a base, size, access permissions and execute-never. No translation; addresses are used as they are. That's why a Cortex-M can't give each process its own address space.
- **Caches:** L1 instruction and data per core, L2 per core or per cluster, L3 in the cluster's DSU. Hardware keeps them **coherent** between cores. Device memory (peripheral registers) is mapped as uncached Device memory.
- **Memory model:** Arm is **weakly ordered**: loads and stores may become visible to other cores in a different order. Barriers fix the order: `DMB` (memory), `DSB` (completion), `ISB` (instruction stream). Atomics use `LDXR`/`STXR`, or the single LSE instructions (`LDADD`, `CAS`) from Armv8.1-A. On Cortex-M the same barriers matter after changing the MPU or `VTOR`.

## 6. Timers

- **A/R-profile:** the **Generic Timer**. A system counter runs at `CNTFRQ_EL0` (54 MHz on the Pi 4). Every core reads it as `CNTVCT_EL0` and has its own timer interrupt (a PPI). Linux's `arch_timer` and QNX's `ClockCycles()` use it on AArch64.
- **M-profile:** **SysTick**, a 24-bit down-counter for the RTOS tick, plus the **DWT cycle counter** (`DWT_CYCCNT`) for exact cycle measurements.

## 7. Boot and power

**A-profile:**
1. Boot ROM.
2. The vendor's loaders: Pi firmware, or Qualcomm PBL → XBL.
3. Trusted Firmware-A: BL31 stays resident at EL3.
4. UEFI or a bootloader, then the hypervisor and/or kernel at EL2/EL1.

Secondary cores are switched on through **PSCI** calls (`CPU_ON`) to the EL3 firmware. Idle and power states go through it too.

**M-profile:** at reset the core reads word 0 of the vector table (initial `MSP`) and word 1 (reset handler address), and starts running C startup code from flash.

## 8. Security features by architecture version

| Feature | What it does | Pi 4 (A72, v8.0) | Q6A (A78/A55, v8.2) | STM32 |
|---|---|---|---|---|
| **TrustZone** | Secure and Non-secure worlds | Present in the core; Pi firmware doesn't set up a TEE (OP-TEE possible) | Used: QTEE in the Secure world | **TrustZone-M** (enable with option byte `TZEN`) |
| **PAN / UAO** | Kernel can't accidentally use user memory | PAN no (v8.1) | Yes | — |
| **PAC** (pointer authentication, v8.3) | Signs return addresses against ROP | No | No | M85 only (PACBTI) |
| **BTI** (v8.5) | Valid branch targets only (against JOP) | No | No | M85 only |
| **MTE** (v8.5) | Memory tagging to catch use-after-free and overflows | No | No | — |
| **CCA / Realms** (v9.2) | Confidential VMs isolated from the hypervisor | No | No | — |

Your two A-profile boards predate PAC/BTI/MTE: a good reason to compare them with a newer Armv9 device later.

## 9. Debug and trace

**CoreSight** is Arm's debug system:
- **JTAG or SWD** to halt cores and read registers.
- **ETM/PTM** instruction trace.
- **ITM** printf-style trace on Cortex-M.
- Cross-triggers between cores.

Fused production devices lock debug. See [APDP](../02_Development-Boards/Dragon-Q6A-QCS6490/Secure-Boot-and-APDP/APDP-Debug-Policy-Flow.md) on the Q6A, and STM32 **RDP** levels.

---

## What to check on your boards to understand the architecture

Run these yourself. Most need only a shell or the STM32 debugger.
- **STM32 column:** STM32CubeIDE debugger: *Window → Show View → Memory* or the *SFRs* view, with the board connected over ST-LINK (SWD).
- **Pi 4 column:** shows Linux (Pi-2) and QNX (Pi-1) where they differ.

| # | What to learn | Raspberry Pi 4 (BCM2711, 4× A72) | QCS6490 (Dragon Q6A, Linux) | STM32 B-U585I-IOT02A (Cortex-M33) |
|---|---|---|---|---|
| 1 | **Which core is it?** | Linux: `grep -E "implementer\|part" /proc/cpuinfo \| sort \| uniq -c` → `0x41` / `0xd08` (A72) · QNX: `pidin syspage=cpuinfo` | Same command: **two different part numbers** = two core types (big A78 + LITTLE A55). Qualcomm's Kryo cores may report Qualcomm's implementer code instead of `0x41`; note what you see | Read `CPUID` at `0xE000ED00`: implementer `0x41`, part number `0xD21` = Cortex-M33 (bits 15:4); note the revision bits |
| 2 | **Architecture features** | `grep -m1 Features /proc/cpuinfo` → `fp asimd evtstrm crc32 cpuid` (Armv8.0: no `atomics`) | Same: expect extra flags such as `atomics`, `asimddp`, `lrcpc` (Armv8.2) | DSP + FPU + TrustZone: check `CPACR` (`0xE000ED88`) for FPU access, and the Security Extension via the SAU (`SAU_TYPE` at `0xE000EDD4` = number of SAU regions) |
| 3 | **Cores and clusters** | `lscpu` → 4 cores, 1 cluster | `lscpu`; `cat /sys/devices/system/cpu/cpu*/cpufreq/cpuinfo_max_freq` → three speed groups (prime, gold, silver) | 1 core |
| 4 | **Which EL does the kernel run at?** | `dmesg \| grep -i "started at EL"` → usually EL2 (Linux can host KVM) | Same command: often **EL1**, because Qualcomm's hypervisor keeps EL2 | Privileged Thread mode after reset: read `CONTROL` in the debugger |
| 5 | **Caches** | `lscpu --caches` → L1d 32 KiB, L1i 48 KiB per core, L2 1 MiB shared | `lscpu --caches` → different L1/L2 per core type plus a shared L3 | ICACHE for code; DCACHE in front of external (Octo-SPI) memory; read their control registers in the SFR view |
| 6 | **MMU / MPU** | `getconf PAGE_SIZE` (4096); `cat /proc/self/maps`; QNX: `pidin syspage=asinfo`, `pidin -p ksh mapinfo` | `getconf PAGE_SIZE`; `cat /proc/<pid>/maps` for a process | `MPU_TYPE` at `0xE000ED90` → number of regions. With TrustZone there's a Secure MPU and a Non-secure MPU (`0xE002ED90`, the non-secure alias) |
| 7 | **Interrupt controller** | `dmesg \| grep -i gic` → GIC-400 (GICv2); `cat /proc/interrupts` · QNX: `pidin syspage=intrinfo`, `pidin irqs` | `dmesg \| grep -i gic` → GICv3 expected; `cat /proc/interrupts` shows per-core counts | NVIC: `NVIC_ISER` (`0xE000E100`); with TrustZone, `NVIC_ITNS` decides which interrupts go to the non-secure world; two vector tables (secure `VTOR_S`, non-secure `VTOR_NS`) |
| 8 | **Timer** | `dmesg \| grep arch_timer` → 54.00 MHz · QNX: `pidin syspage=qtime` | `dmesg \| grep arch_timer` → its frequency (Qualcomm usually 19.2 MHz) | `SysTick` at `0xE000E010`; enable `DWT_CYCCNT` (`0xE0001004`) and count cycles of a loop |
| 9 | **Boot chain** | Pi ROM → EEPROM → `start4.elf` → kernel / IFS ([QNX steps](../05_Operating-System/QNX/QNX-Boot-Sequence.md)) | PBL → XBL → UEFI → Linux ([secure boot flow](../02_Development-Boards/Dragon-Q6A-QCS6490/Secure-Boot-and-APDP/Secure-Boot-Flow.md)) | TZEN=0: vector table at `0x08000000` (word 0 = SP, word 1 = reset). TZEN=1: boot starts in the **secure** world (secure alias `0x0C00_0000`), which then starts the non-secure image |
| 10 | **CPU power / bring-up** | `dmesg \| grep -i psci`; `ls /sys/devices/system/cpu/cpu0/cpuidle` | Same; compare idle states of big and little cores | Low-power modes (Sleep/Stop/Standby) in the reference manual |
| 11 | **TrustZone** | No TEE by default; try OP-TEE ([Home Lab guide 4](../01_Home-Lab/04-Raspberry-Pi-OP-TEE.md)) | `ls /dev \| grep -i -E "tee\|qsee\|qcom"` → QTEE interfaces ([QTEE](../04_Hardware-Security-Module/QTEE/)) | Option byte `TZEN` in STM32CubeProgrammer (read it first). Secure/non-secure aliases: flash `0x0C00_0000`/`0x0800_0000`, SRAM `0x3000_0000`/`0x2000_0000`. ⚠ Turning `TZEN` off again needs an RDP regression that **erases flash**: see guide 7 before changing it |
| 12 | **Memory ordering** | Write a two-thread test with and without `__atomic_thread_fence` / `DMB`; watch the rare reordering | Same; it shows up more on big out-of-order cores | Single core: barriers needed after MPU/VTOR changes (`DSB` + `ISB`) |
| 13 | **Vector unit** | NEON (`asimd`): compile with `-O3`, inspect with `objdump -d` for `v` registers | NEON + dot product (`asimddp`) | DSP instructions (`SMLAD`), single-precision FPU; no Helium (that's M52/M55/M85) |
| 14 | **Performance counters** | `sudo perf stat -e cycles,instructions,cache-misses ls` (Linux) | Same; run once pinned to a big core and once to a little core (`taskset`) | `DWT_CYCCNT` cycle counts |
| 15 | **Faults** | Linux: a NULL dereference → `SIGSEGV` (MMU fault, ESR in `dmesg` for kernel faults) | Same | Trigger a fault in a test build and read `CFSR` (`0xE000ED28`) and `HFSR` in the debugger |
| 16 | **Debug access** | JTAG on GPIO with `enable_jtag_gpio=1` in `config.txt` | Production-locked unless APDP allows it ([APDP](../02_Development-Boards/Dragon-Q6A-QCS6490/Secure-Boot-and-APDP/APDP-Debug-Policy-Flow.md)) | SWD through the on-board STLINK-V3E. ⛔ **Never** set RDP Level 2 while learning: it locks debug, and leaving it needs a password provisioned in advance |

### Suggested order

1. Rows 1–3 on all three boards: identify each core and its features.
2. Rows 4, 7, 8, 9: see how the privilege levels, interrupts, timers and boot fit together. Compare with the QNX boot sequence.
3. Rows 5, 6, 12, 14: memory system and performance. Measure, don't guess.
4. Rows 11, 15, 16: security and debug, the parts that matter for your research.

## References

- Arm Architecture Reference Manual for A-profile (exception levels, MMU, memory model, Generic Timer): https://developer.arm.com/documentation/ddi0487/latest
- Armv7-M and Armv8-M Architecture Reference Manuals (NVIC, MPU, SCB registers, TrustZone-M): https://developer.arm.com/documentation/ddi0403/latest · https://developer.arm.com/documentation/ddi0553/latest
- Arm Cortex-M resources (manuals per core, Helium, PACBTI): https://developer.arm.com/community/arm-community-blogs/b/architectures-and-processors-blog/posts/cortex-m-resources
- Arm GIC architecture specification: https://developer.arm.com/documentation/ihi0069/latest
- Trusted Firmware-A (BL31, PSCI): https://www.trustedfirmware.org/projects/tf-a/
- Linux arm64 documentation (booting, CPU feature registers, `/proc/cpuinfo` flags): https://docs.kernel.org/arch/arm64/
- Raspberry Pi `config.txt` (`enable_jtag_gpio`): https://www.raspberrypi.com/documentation/computers/config_txt.html
- STM32U585 datasheet, reference manual RM0456 and board user manual UM2839 (st.com)
- B-U585I-IOT02A product page: https://www.st.com/en/evaluation-tools/b-u585i-iot02a.html · STM32U585AI: https://www.st.com/en/microcontrollers-microprocessors/stm32u585ai.html
