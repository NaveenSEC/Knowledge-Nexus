# Linux kernel QEMU lab: build, boot, explore and debug a real kernel

[← Linux](README.md) · Theory: [How the Linux kernel works](Linux-Kernel-Architecture.md) · Scripts: [kernel-qemu-lab/](kernel-qemu-lab/)

> [!WARNING]
> **Heads-up: how this content was made.** Written **with the help of Claude** (Anthropic's AI assistant). Every step below was **actually run on 13 Dec 2026** (Ubuntu 24.04 host, Linux v6.12, QEMU x86_64, 2 CPU cores) and the outputs shown are real, shortened. It runs in a VM, so nothing here can harm your PC. Your times and addresses will differ.

You don't need a board to see a kernel work: **QEMU** emulates a PC. You build a tiny kernel, give it a tiny user space (initramfs), boot it, look inside, load your own kernel module, and stop the boot with GDB to see the code flow from [the architecture page](Linux-Kernel-Architecture.md#2-boot-and-initialisation-code-flow).

```mermaid
flowchart LR
    SRC["Linux source<br/>v6.12"] -- "build_kernel.sh<br/>tinyconfig + options" --> BZ["bzImage<br/>(~1 MB kernel)"]
    INIT["init.c or BusyBox"] -- "make_initramfs.sh" --> RD["initramfs.cpio.gz"]
    BZ --> Q["QEMU x86_64<br/>run_qemu.sh"]
    RD --> Q
    Q --> CON["Serial console<br/>(your terminal)"]
    GDB["gdb + vmlinux<br/>(symbols)"] -. "tcp :1234" .-> Q
    MOD["hello.ko<br/>(your module)"] --> RD
```

## 0. Set up the host (once)

Works on Ubuntu (also inside your VirtualBox VM or WSL2):

```bash
sudo apt install -y git build-essential flex bison bc libelf-dev libssl-dev cpio \
                    qemu-system-x86 busybox-static gdb
cd Knowledge-Nexus/05_Operating-System/Linux/kernel-qemu-lab
```

The scripts use `~/kernel-lab` as a work folder (change with `WORK=/path`). The kernel source is about 1.5 GB after building.

## Experiment 1: smallest kernel, your own PID 1

```bash
./build_kernel.sh tiny          # git clone v6.12 (shallow), make tinyconfig, enable boot options, build
./make_initramfs.sh tiny        # compiles init.c statically into /init
./run_qemu.sh tiny              # boot; exit QEMU with Ctrl-A then X if it doesn't power off
```

What `build_kernel.sh tiny` enables on top of `tinyconfig`:

| Option | Why |
|---|---|
| `64BIT` | x86_64 kernel |
| `PRINTK`, `TTY`, `SERIAL_8250`, `SERIAL_8250_CONSOLE` | Kernel messages and a console on the emulated serial port |
| `BLK_DEV_INITRD`, `RD_GZIP` | Unpack the gzip initramfs into a RAM file system |
| `BINFMT_ELF`, `BINFMT_SCRIPT` | Run ELF programs and `#!` scripts |
| `PROC_FS`, `SYSFS`, `DEVTMPFS` | `/proc`, `/sys`, `/dev` |

Result here: **`bzImage` = 917 KB**, built in **1 min 27 s** on 2 cores. Boot output (end):

```text
Unpacking initramfs...
Serial: 8250/16550 driver, 4 ports, IRQ sharing disabled
serial8250: ttyS0 at I/O 0x3f8 (irq = 4, base_baud = 115200) is a 16550A
Freeing unused kernel image (initmem) memory: 536K
Run /init as init process

*** Hello from PID 1 on Linux 6.12.0 (x86_64) ***
MemTotal:         121628 kB
reboot: Power off not available: System halted instead
```

Your `/init` ([init.c](kernel-qemu-lab/init.c)) is **PID 1**: the first user-space process the kernel starts. The tiny kernel has no ACPI, so it can only halt (exit QEMU with Ctrl-A X); the lab kernel below powers off cleanly.

> 💡 Try: `./run_qemu.sh tiny rdinit=/nothing`. The kernel walks its fallback list and panics (real output):
>
> ```text
> Run /sbin/init as init process
> Run /etc/init as init process
> Run /bin/init as init process
> Run /bin/sh as init process
> Kernel panic - not syncing: No working init found.  Try passing init= option to kernel.
> ```
>
> That list and message come from `kernel_init()` in `init/main.c`.

## Experiment 2: lab kernel with a BusyBox shell, explore the running kernel

```bash
./build_kernel.sh lab           # tiny + modules, debug info, ACPI, futex/epoll for BusyBox (~2.5 min)
./make_initramfs.sh busybox
./run_qemu.sh busybox
```

You get a root shell inside the VM. Things to try (real output from this run):

```text
/ # uname -a
Linux (none) 6.12.0 #2 Sun Dec 13 22:18:47 IST 2026 x86_64 GNU/Linux
/ # ps
PID   USER     COMMAND
    1 0        {init} /bin/sh /init nokaslr      <- PID 1 = our init script
    2 0        [kthreadd]                        <- PID 2 = parent of all kernel threads
    3 0        [pool_workqueue_]
    4 0        [kworker/0:0-eve]                 <- workqueue threads (bottom halves)
/ # head -6 /proc/interrupts
           CPU0
  0:         48   IO-APIC   2-edge      timer
  1:          9   IO-APIC   1-edge      i8042    <- keyboard controller
  4:         58   IO-APIC   4-edge      ttyS0    <- the serial port you are typing on
  9:          0   IO-APIC   9-fasteoi   acpi
/ # ls /sys/bus
acpi  clockevents  clocksource  container  cpu  event_source  hid  mei  pci  platform  pnp  serial-base  serio  workqueue
/ # dmesg | grep -E "Linux version|Command line|Unpacking initramfs|Freeing unused kernel|Run /init"
Linux version 6.12.0 (root@vm) (gcc ... 13.3.0, GNU ld ... 2.42) #2 ...
Command line: console=ttyS0 panic=-1 nokaslr
Unpacking initramfs...
Freeing unused kernel image (initmem) memory: 608K
Run /init as init process
/ # poweroff -f
ACPI: PM: Preparing to enter system sleep state S5
reboot: Power down
```

| Command | What you learn |
|---|---|
| `dmesg` | The whole boot story, in the order of the [code flow](Linux-Kernel-Architecture.md#22-inside-start_kernel-v612-selected-calls-in-order) |
| `cat /proc/cmdline` | Kernel parameters from the bootloader (QEMU `-append`) |
| `cat /proc/interrupts`, `cat /proc/softirqs` | Interrupt lines and counts; type something and watch `ttyS0` grow |
| `cat /proc/meminfo`, `free` | Memory management view |
| `ps`, `ls /proc/1/` | Tasks; each process is a directory in `/proc` |
| `ls /sys/bus /sys/class` | The device model: buses, devices, drivers |
| `cat /proc/kallsyms \| grep start_kernel` | Kernel symbols (here addresses are real because we boot with `nokaslr`) |

## Experiment 3: write and load your own kernel module

[hello_module/hello.c](kernel-qemu-lab/hello_module/hello.c) prints a message on load/unload and has a parameter.

```bash
make -C hello_module                         # builds hello.ko against ~/kernel-lab/linux
EXTRA=hello_module/hello.ko ./make_initramfs.sh busybox
./run_qemu.sh busybox
```

Inside the VM (real output):

```text
/ # insmod /lib/hello.ko who=QEMU
hello: loading out-of-tree module taints kernel.
hello: loaded by 'insmod' (PID 30), hello QEMU
/ # lsmod
Module                  Size  Used by    Tainted: G
hello                  12288  0
/ # cat /sys/module/hello/parameters/who
QEMU
/ # rmmod hello
hello: unloaded
```

What happened: `insmod` passed the module to the kernel with the `init_module` / `finit_module` system call, the kernel linked `hello.ko` into kernel memory, resolved `_printk` and friends from `Module.symvers`, and ran `hello_init()` in kernel mode; `current->comm` shows the user process that triggered it.

> Note: out-of-tree modules need the kernel's `Module.symvers`; `build_kernel.sh lab` runs `make modules` to create it.

## Experiment 4: stop the boot with GDB and watch the code flow

Terminal 1:

```bash
./run_qemu.sh tiny --gdb        # QEMU starts paused and waits for GDB on port 1234
```

Terminal 2:

```bash
gdb -x gdb_boot.gdb ~/kernel-lab/linux/vmlinux
```

[gdb_boot.gdb](kernel-qemu-lab/gdb_boot.gdb) sets breakpoints on `start_kernel`, `rest_init` and `run_init_process`. Real backtraces from this run:

```text
Breakpoint 1, start_kernel () at init/main.c:904
#0  start_kernel () at init/main.c:904
#1  x86_64_start_reservations (...) at arch/x86/kernel/head64.c:507
#2  x86_64_start_kernel (...) at arch/x86/kernel/head64.c:488
#3  secondary_startup_64 () at arch/x86/kernel/head_64.S:413

Breakpoint 2, rest_init () at init/main.c:706
#0  rest_init () at init/main.c:706
#1  start_kernel () at init/main.c:1105
...

Breakpoint 3, run_init_process (init_filename=0xffffffff81491087 "/init") at init/main.c:1382
$1 = 0xffffffff81491087 "/init"
#0  run_init_process (init_filename=... "/init") at init/main.c:1382
#1  kernel_init (unused=0x0) at init/main.c:1495
#2  ret_from_fork (...) at arch/x86/kernel/process.c:147
#3  ret_from_fork_asm () at arch/x86/entry/entry_64.S:244
```

Read it from the bottom up:

| Stop | What it proves |
|---|---|
| 1 | Assembly entry (`head_64.S`) → C (`x86_64_start_kernel`) → `start_kernel()`: the path in [section 2.1](Linux-Kernel-Architecture.md#21-from-power-on-to-start_kernel) |
| 2 | `start_kernel()` ends by calling `rest_init()` |
| 3 | `run_init_process("/init")` runs in **`kernel_init`**, which started as a new task through `ret_from_fork`: this is the thread that becomes **PID 1** |

More GDB things to try: `break do_initcalls`, `break schedule`, `info threads`, `p jiffies`, `lx-dmesg` and `lx-ps` (kernel GDB helper scripts; add `add-auto-load-safe-path ~/kernel-lab/linux` to `~/.gdbinit`).

## Experiment 5: kernel parameters and boot changes

| Try | Effect |
|---|---|
| `./run_qemu.sh busybox quiet` | Fewer boot messages (`loglevel` lowered) |
| `./run_qemu.sh busybox initcall_debug` | Every initcall printed with its time: see `do_initcalls()` live |
| `./run_qemu.sh busybox rdinit=/bin/sh` | Skip the init script; the kernel runs `/bin/sh` as PID 1 |
| `./run_qemu.sh tiny rdinit=/nothing` | "No working init found" panic |
| Remove `PRINTK` and rebuild | Kernel boots silently: see why printk is step 3 of a minimal kernel |

## Next steps

| Step | Idea |
|---|---|
| arm64 | Cross-compile with `ARCH=arm64 CROSS_COMPILE=aarch64-linux-gnu-`, enable `SERIAL_AMBA_PL011` + `_CONSOLE`, boot with `qemu-system-aarch64 -M virt -cpu cortex-a57 -kernel arch/arm64/boot/Image` |
| Real board | Same kernel ideas on the Pi 4: [Build Linux for Pi 4](Build-Linux-Image-Raspberry-Pi-4.md) |
| Security | Enable `SECURITY_LANDLOCK`, `SECCOMP`, `STACKPROTECTOR_STRONG`, `MODULE_SIG_FORCE` and watch module loading fail for unsigned `hello.ko` |
| Tracing | Enable `FTRACE` and use `/sys/kernel/tracing` to trace `schedule` or system calls |

## Files

| File | Purpose |
|---|---|
| [build_kernel.sh](kernel-qemu-lab/build_kernel.sh) | Clone v6.12, `tinyconfig`, enable options (`tiny` or `lab`), build |
| [make_initramfs.sh](kernel-qemu-lab/make_initramfs.sh) | Build `initramfs-tiny` (init.c) or `initramfs-busybox` |
| [run_qemu.sh](kernel-qemu-lab/run_qemu.sh) | Boot in QEMU on the serial console; `--gdb` waits for GDB |
| [init.c](kernel-qemu-lab/init.c) | Minimal PID 1 |
| [hello_module/](kernel-qemu-lab/hello_module/) | Hello-world kernel module + Makefile |
| [gdb_boot.gdb](kernel-qemu-lab/gdb_boot.gdb) | Breakpoints that follow the boot code flow |
