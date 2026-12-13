# How the Linux kernel works: architecture, boot code flow, and building a minimal kernel

[← Linux](README.md) · Hands-on: [QEMU kernel lab](Linux-Kernel-QEMU-Lab.md)

> [!WARNING]
> **Heads-up: how this content was made.** Written from the **Linux kernel source (v6.12)** and public kernel documentation **with the help of Claude** (Anthropic's AI assistant). Function names in the code-flow section were taken from the actual v6.12 source (`init/main.c`, `arch/x86/kernel/head_64.S`, `arch/arm64/kernel/head.S`) and the minimal build was **run and booted in QEMU** on 13 Dec 2026. Newer kernels rename or move some functions.

## 1. Big picture

Linux is a **monolithic, modular** kernel: all core services (scheduler, memory, file systems, networking, drivers) run in one privileged address space, but most drivers and features can be built as **loadable modules**.

```mermaid
flowchart TB
    subgraph US["User space (EL0 / ring 3)"]
        APP["Applications"] --> LIBC["C library (glibc, musl)"]
        INIT["PID 1: init / systemd"]
    end
    LIBC -- "system call (syscall / svc instruction)" --> SCI
    subgraph KS["Kernel space (EL1 / ring 0)"]
        SCI["System call interface"]
        SCI --> PM["Process management<br/>fork, exec, signals"]
        SCI --> VFS["VFS<br/>files, directories, mounts"]
        SCI --> NET["Networking<br/>sockets, TCP/IP, netfilter"]
        SCI --> MMI["Memory management<br/>mmap, brk, page faults"]
        PM --> SCHED["Scheduler (EEVDF since 6.6)"]
        VFS --> FS["File systems<br/>ext4, btrfs, proc, sysfs, tmpfs"]
        FS --> BLK["Block layer + I/O schedulers"]
        NET --> NDRV["Network drivers"]
        MMI --> PAGE["Page allocator, slab (SLUB), page cache"]
        SEC["Security: LSM (SELinux, AppArmor), capabilities, seccomp, namespaces, cgroups"]
        DM["Device model + drivers<br/>(bus, device, driver; sysfs)"]
        BLK --> DM
        NDRV --> DM
        IRQ["Interrupts, softirqs, workqueues, timers"]
        ARCH["Architecture code (arch/x86, arch/arm64):<br/>boot, MMU, exceptions, context switch"]
    end
    DM --> HW["Hardware"]
    ARCH --> HW
```

| Subsystem | Source directory | Job |
|---|---|---|
| Architecture code | `arch/<arch>/` | Boot entry, page tables, exception vectors, context switch, syscall entry |
| Core / process management | `kernel/` | Tasks, scheduler (`kernel/sched/`), signals, timers, workqueues, RCU, printk |
| Memory management | `mm/` | Page allocator (buddy), SLUB, virtual memory areas, page cache, swap, OOM |
| Virtual file system | `fs/` | One API for all file systems, plus each file system |
| Networking | `net/` | Sockets, protocols, routing, netfilter |
| Drivers | `drivers/` | Device model, buses (PCI, USB, platform), all device drivers |
| Block layer | `block/` | Request queues for storage |
| Security | `security/` | LSM hooks and modules, keyrings, integrity (IMA) |
| Init | `init/` | `start_kernel()`, initcalls, starting PID 1 |
| IPC | `ipc/` | System V IPC, message queues |
| Build system | `Makefile`, `Kconfig`, `scripts/` | Kconfig (configuration) and Kbuild (compilation) |

### Key design ideas

| Idea | What it means |
|---|---|
| **User/kernel split** | User code runs unprivileged; it enters the kernel only through system calls, exceptions (page faults) or interrupts |
| **Everything is a file** | Devices, pipes, sockets, `/proc` and `/sys` all use the VFS file API |
| **Process = task_struct** | Threads and processes are both tasks; `clone()` flags decide what is shared |
| **Virtual memory per process** | Each process has its own page tables; the kernel is mapped in every process |
| **Device model** | Bus → device → driver matching; Device Tree (Arm) or ACPI (x86) describes hardware |
| **Initcalls** | Subsystems register `*_initcall()` functions that run in levels at boot |
| **Modules** | `insmod` links code into the running kernel; symbols exported with `EXPORT_SYMBOL` |
| **Kconfig** | Thousands of `CONFIG_` options select what is built in (`y`), as module (`m`) or not at all |

## 2. Boot and initialisation code flow

### 2.1 From power-on to `start_kernel()`

```mermaid
flowchart TB
    FW["Firmware<br/>x86: BIOS/UEFI · Pi 4: start4.elf · Qualcomm: PBL → XBL → UEFI"] --> BL["Bootloader (GRUB, U-Boot, UEFI stub)<br/>loads kernel image, initramfs, DTB / ACPI tables, command line"]
    BL --> DECOMP["x86: arch/x86/boot/ setup code + decompressor<br/>(bzImage unpacks vmlinux)"]
    DECOMP --> X86["arch/x86/kernel/head_64.S: startup_64<br/>→ startup_64_setup_gdt_idt, __startup_64 (early page tables)<br/>→ common_startup_64"]
    X86 --> X86C["arch/x86/kernel/head64.c:<br/>x86_64_start_kernel() → x86_64_start_reservations()"]
    BL --> ARM["arm64: arch/arm64/kernel/head.S: primary_entry<br/>→ __pi_create_init_idmap, init_kernel_el (EL2/EL1), __cpu_setup<br/>→ __primary_switch (MMU on) → __primary_switched"]
    X86C --> SK["init/main.c: start_kernel()"]
    ARM --> SK
```

### 2.2 Inside `start_kernel()` (v6.12, selected calls in order)

```mermaid
flowchart TB
    A["start_kernel()"] --> B["set_task_stack_end_magic, smp_setup_processor_id,<br/>cgroup_init_early, local_irq_disable, boot_cpu_init"]
    B --> C["setup_arch(&command_line)<br/>memory map (e820 / DT), early page tables, CPU features, ACPI / DT parsing"]
    C --> D["setup_command_line, setup_per_cpu_areas,<br/>parse_early_param, parse_args"]
    D --> E["setup_log_buf, vfs_caches_init_early, trap_init"]
    E --> F["mm_core_init()<br/>buddy allocator + SLUB ready"]
    F --> G["sched_init()<br/>runqueues, idle task"]
    G --> H["rcu_init, early_irq_init, init_IRQ, tick_init,<br/>init_timers, hrtimers_init, softirq_init, timekeeping_init, time_init"]
    H --> I["local_irq_enable()<br/>interrupts on"]
    I --> J["console_init()<br/>printk reaches the console"]
    J --> K["calibrate_delay, pid_idr_init, cred_init, fork_init,<br/>proc_caches_init, security_init, vfs_caches_init,<br/>signals_init, proc_root_init, cgroup_init"]
    K --> L["rest_init()"]
```

### 2.3 `rest_init()`: the first threads

```mermaid
flowchart LR
    R["rest_init()"] --> P1["user_mode_thread(kernel_init) → PID 1"]
    R --> P2["kernel_thread(kthreadd) → PID 2<br/>(creates all other kernel threads)"]
    R --> IDLE["cpu_startup_entry(CPUHP_ONLINE)<br/>boot CPU becomes the idle task (PID 0)"]
    P1 --> KIF["kernel_init_freeable()<br/>smp_prepare_cpus, do_pre_smp_initcalls,<br/>smp_init (other CPUs), sched_init_smp,<br/>do_basic_setup(), wait_for_initramfs,<br/>console_on_rootfs, prepare_namespace"]
    KIF --> DBS["do_basic_setup()<br/>driver_init, init_irq_proc, do_ctors, do_initcalls()"]
    DBS --> IC["do_initcalls(): levels<br/>pure → core → postcore → arch → subsys → fs → device → late<br/>(every driver and subsystem init function)"]
    KIF --> FREE["free_initmem<br/>('Freeing unused kernel image memory')"]
    FREE --> RUN["run_init_process():<br/>1. rdinit= or /init in initramfs<br/>2. init= on command line<br/>3. /sbin/init, /etc/init, /bin/init, /bin/sh<br/>else panic('No working init found')"]
    RUN --> USER["PID 1 in user space<br/>(systemd, BusyBox init, your own init)"]
```

You can see these steps in the boot log of the QEMU lab: `Unpacking initramfs...` (populate rootfs), `Serial: 8250/16550 driver` (a device initcall), `Freeing unused kernel image (initmem) memory` (free_initmem) and `Run /init as init process` (run_init_process).

### 2.4 After boot: how the kernel runs

| Event | Path through the kernel |
|---|---|
| **System call** | `syscall` (x86) / `svc` (arm64) → entry code saves registers → `sys_call_table[nr]` → e.g. `ksys_read()` → VFS → file system / driver → return to user |
| **Page fault** | CPU exception → `exc_page_fault()` / `do_mem_abort()` → `handle_mm_fault()` → allocate page / read from page cache / send SIGSEGV |
| **Interrupt** | Interrupt controller → arch entry → `generic_handle_irq` → driver handler (top half) → softirq / threaded IRQ / workqueue (bottom half) |
| **Timer tick / preemption** | Timer interrupt → scheduler tick → `schedule()` → `context_switch()` (switch page tables and registers) |
| **Process creation** | `fork()` → `kernel_clone()` → `copy_process()` (copy/share mm, files, signals) → `wake_up_new_task()`; `execve()` → load ELF → new memory map |

## 3. If you want to design a minimal kernel: what you need, step by step

Two ways to read "design a minimal kernel": (A) build the **smallest Linux** that boots, or (B) understand which **components any kernel needs** if you write one yourself.

### A. The smallest Linux that boots (tested)

| Step | What | Command / option |
|---|---|---|
| 1 | Get the source | `git clone --depth 1 --branch v6.12 https://github.com/torvalds/linux.git` |
| 2 | Start from the smallest config | `make tinyconfig` (nearly everything off) |
| 3 | Turn on only what boot needs | `64BIT`, `PRINTK`, `TTY`, `SERIAL_8250` + `SERIAL_8250_CONSOLE` (x86 serial; on arm64: `SERIAL_AMBA_PL011` + `_CONSOLE`), `BLK_DEV_INITRD` + `RD_GZIP`, `BINFMT_ELF`, `PROC_FS`, `SYSFS`, `DEVTMPFS` |
| 4 | Build | `make -j$(nproc) bzImage` → about **0.9 MB** kernel in ~1.5 min on 2 cores |
| 5 | Give it a PID 1 | Tiny static C program or BusyBox in an initramfs (`cpio -H newc`) |
| 6 | Boot | `qemu-system-x86_64 -kernel bzImage -initrd initramfs.cpio.gz -append "console=ttyS0" -nographic` |

Full scripts and output: [QEMU kernel lab](Linux-Kernel-QEMU-Lab.md).

### B. Components every kernel needs (in the order you build them)

| # | Component | Minimal version | Linux equivalent |
|---|---|---|---|
| 1 | **Toolchain + linker script** | Cross-compiler, freestanding C (`-ffreestanding -nostdlib`), a linker script placing code at the load address | `arch/*/kernel/vmlinux.lds.S` |
| 2 | **Entry code (assembly)** | Set up a stack, clear BSS, jump to C | `head_64.S`, `head.S` |
| 3 | **Console output** | Write characters to a UART | `earlycon`, `printk` |
| 4 | **CPU setup** | x86: GDT, 64-bit mode; arm64: exception level, system registers | `startup_64`, `init_kernel_el` |
| 5 | **Exceptions and interrupts** | Vector table, handlers for faults, timer and UART interrupts, interrupt controller (APIC / GIC) | `trap_init`, `init_IRQ` |
| 6 | **Physical memory manager** | Find usable RAM (e820 / Device Tree), bitmap or buddy page allocator | `memblock`, buddy allocator |
| 7 | **Virtual memory** | Page tables, enable the MMU, map kernel high | `setup_arch`, `paging_init` |
| 8 | **Kernel heap** | `kmalloc` on top of pages | SLUB |
| 9 | **Timer** | Periodic tick → time keeping and preemption | clockevents, `tick_init` |
| 10 | **Tasks and scheduler** | Task structure, context switch, round-robin run queue | `task_struct`, `schedule()` |
| 11 | **System calls and user mode** | Switch to EL0/ring 3, syscall entry, a few calls (write, exit) | syscall table |
| 12 | **Program loading** | Load a flat binary or ELF from an embedded RAM disk | `binfmt_elf`, initramfs |
| 13 | **File system layer** | RAM file system with open/read/write | VFS + ramfs |
| 14 | **Drivers** | Keyboard/UART input, block device, then a device model | `drivers/` |
| 15 | **Synchronisation and SMP** | Spinlocks, start other cores | `spinlock`, `smp_init` |
| 16 | **Security basics** | Separate address spaces, no executable stack, user/kernel memory checks | SMEP/SMAP/PAN, W^X, `copy_from_user` |

Good learning projects for part B: **xv6** (MIT teaching kernel, RISC-V/x86), the **OSDev wiki**, and **"Writing an OS in Rust"** (blog_os). Read `init/main.c` alongside them.

## 4. Security-relevant kernel features

| Feature | Purpose | Config |
|---|---|---|
| KASLR | Randomise kernel address | `RANDOMIZE_BASE` |
| Stack protector, FORTIFY, CFI | Stop memory-corruption exploits | `STACKPROTECTOR_STRONG`, `FORTIFY_SOURCE`, `CFI_CLANG` |
| SMEP/SMAP (x86), PAN/PXN, PAC, BTI (arm64) | Kernel can't execute or freely access user memory | Hardware features enabled by default where present |
| LSMs | Mandatory access control | `SECURITY_SELINUX`, `SECURITY_APPARMOR`, `SECURITY_LANDLOCK` |
| seccomp, namespaces, cgroups | Sandboxing and containers | `SECCOMP`, `NAMESPACES`, `CGROUPS` |
| Module signing, lockdown | Only signed modules; restrict root from changing the kernel | `MODULE_SIG_FORCE`, `SECURITY_LOCKDOWN_LSM` |
| dm-verity, IMA | Verified root file system, integrity measurement | `DM_VERITY`, `IMA` |

More: [Linux security notes](README.md) · [Ways to build Linux](Ways-to-Build-Linux.md).

## References

- Kernel source v6.12: `init/main.c`, `arch/x86/kernel/head_64.S`, `arch/x86/kernel/head64.c`, `arch/arm64/kernel/head.S`, https://github.com/torvalds/linux/tree/v6.12
- Kernel documentation: https://docs.kernel.org (admin guide, kernel parameters, core API)
- *Linux Kernel Development* (Robert Love), *Understanding the Linux Kernel* (Bovet & Cesati), *Linux Device Drivers* (Corbet, Rubini, Kroah-Hartman, free online)
- xv6: https://pdos.csail.mit.edu/6.828/ · OSDev wiki: https://wiki.osdev.org · blog_os: https://os.phil-opp.com
