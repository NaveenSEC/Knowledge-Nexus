# QNX 8.0 command reference: 90 commands, expert tools and security checks (Raspberry Pi 4)

[← QNX](README.md) · Use with: [Boot sequence in 20 steps](QNX-Boot-Sequence.md) · [Build a QNX image](Build-QNX-Image-Raspberry-Pi-4.md)

> [!WARNING]
> **Heads-up: how this content was made.** The information here is gathered from **publicly available documents**: vendor and standards documentation, open-source projects and papers, linked in each page's references. It was researched and written **with the help of Claude**, Anthropic's AI assistant. It can contain mistakes or be out of date, so check the linked original sources before you rely on it, especially for hardware steps marked ⛔ and for security decisions.

Run these on the Pi 4 (serial console or SSH) to learn how a QNX system is put together. The "What to expect" column describes the **kind** of output. Exact numbers, names and versions depend on your image.

**Before you start:**
- **Which image:** the CTI / quick-start image ([Route B](Build-QNX-Image-Raspberry-Pi-4.md#route-b-build-the-full-image-with-the-custom-target-image-cti)) has most of these tools. A minimal BSP image ([Route C](Build-QNX-Image-Raspberry-Pi-4.md#route-c-build-the-boot-image-yourself-with-the-bsp)) only has the files listed in its buildfile. If you get `not found`, add the tool to the buildfile, or run it on the CTI image.
- **Root:** some commands need root (`su`, or `root` on the console).
- **Help:** `use <command>` prints a command's usage message, if the binary still has it.

## 1. System information

| S.No | Command | What it does | What to expect |
|---|---|---|---|
| 1 | `uname -a` | OS name, host name, release, CPU type | `QNX <hostname> 8.0.x … aarch64le` |
| 2 | `pidin info` | System summary | CPU type, QNX release, free/total memory, boot time, process and thread counts, one line per processor with its speed (4 processors on a Pi 4) |
| 3 | `pidin syspage=cpuinfo` | CPU section of the system page built by startup | 4 entries, one per Cortex-A72 core |
| 4 | `pidin syspage=asinfo` | Physical memory map from startup | Named ranges for RAM, devices and the image; the RAM total should match your Pi's size |
| 5 | `pidin syspage=qtime` | Timer information | `cycles_per_sec` and other timer fields; the same value `bootmark` divides by |
| 6 | `pidin syspage=intrinfo` | Interrupt controller layout | Ranges of interrupt vectors handled by the board's callouts |
| 7 | `pidin syspage=callout` | Board-specific callout routines | Entries for the timer, interrupt and power/reboot callouts |
| 8 | `pidin syspage` | The whole system page | Every section; long output: pipe it to `less` or a file |
| 9 | `date` | Current date and time | The Pi 4 has **no battery-backed clock**: the time is wrong after power-on until it's set or synced over the network |

## 2. Processes and threads

| S.No | Command | What it does | What to expect |
|---|---|---|---|
| 10 | `pidin` | Default list: one line per thread | Columns for PID, TID, name, priority, state, what the thread is blocked on. Many threads show `RECEIVE`: servers waiting for messages |
| 11 | `pidin -p 1` | Threads of the kernel and process manager | `procnto-smp-instr` with several threads, including **one idle thread per CPU at priority 0** |
| 12 | `pidin arguments` (`pidin ar`) | Command line of each process | The exact driver options from the boot script, e.g. the serial and SD-card drivers |
| 13 | `pidin threads` | Thread state and blocking reason | `RECEIVE`, `REPLY`, `SEND`, `NANOSLEEP`, `READY` …: QNX's message-passing states |
| 14 | `pidin family` | Parents, children, sessions | Most drivers are children of `procnto` (started by the boot script); your shell's commands are its children |
| 15 | `pidin -p ksh memory` | Memory of one process | Code, data, heap, shared libraries and the stack of each thread |
| 16 | `pidin -p ksh fds` | Connections and file descriptors | fd 0/1/2 connected to the console or SSH terminal |
| 17 | `pidin times` | Start time and CPU time | Drivers started in the first seconds; busy processes have more CPU time |
| 18 | `pidin libs` | Shared libraries per process | `libc.so…` in almost every process |
| 19 | `pidin irqs` | Interrupts attached by each process | The serial, SD-card and network drivers each own interrupts. In QNX, drivers are normal processes |
| 20 | `pidin environment -p ksh` | Environment of a process | `PATH`, `LD_LIBRARY_PATH`, `HOME`, … |
| 21 | `top` | Live CPU use per process | Mostly idle; QNX's `hogs` page recommends `top` on multicore systems |
| 22 | `hogs -i 1` | Processes sorted by CPU use, one update | PID, NAME, MSEC, PIDS, SYS, MEMORY columns (approximate) |
| 23 | `slay -s SIGTERM <name>` | Send a signal to processes **by name** (QNX-specific) | The process ends; with several matches it asks for confirmation unless you add `-f` |

## 3. Scheduling and real time

| S.No | Command | What it does | What to expect |
|---|---|---|---|
| 24 | `pidin sched` | Scheduling parameters per thread | Priority and policy (FIFO, round-robin, …) for every thread |
| 25 | `on -p 20f <command>` | Run a command at priority 20 with FIFO scheduling | The command's thread shows priority 20 in `pidin`. 1–63 need no special rights |
| 26 | `on -C 1 <command>` | Run a command only on CPU 1 | `pidin rmasks` shows a runmask of CPU 1 for it |
| 27 | `pidin rmasks` | Runmasks and inherit masks | Default: all CPUs allowed |
| 28 | `slay -P 30 <name>` | Change the priority of a running process | `pidin -p <name>` shows the new priority |
| 29 | `time <command>` | How long a command runs | Real, user and system time after the command ends |

## 4. Boot image (IFS)

| S.No | Command | What it does | What to expect |
|---|---|---|---|
| 30 | `ls -l /proc/boot` | Files inside the boot image | Exactly the files listed in the buildfile; read-only |
| 31 | `use -i /proc/boot/<file>` | Build properties of a binary | Lines such as `QNX_BUILDID=…` |
| 32 | `use ls` | Usage message of a command | Options of `ls`; may be missing if it was stripped from the image |
| 33 | `dumpifs ifs-rpi4.bin` (**build PC**) | List what's inside an IFS file | Offsets, sizes and names: startup header, `startup.*`, image directory, files |
| 34 | `dumpifs -x -d out ifs-rpi4.bin` (**build PC**) | Extract the files | A folder with the image's contents |
| 35 | `mkifs -v -r../install rpi4.build ifs-rpi4.bin` (**build PC**) | Build the IFS from the buildfile | A table of everything placed in the image, with addresses and sizes |

## 5. Logs and tracing

| S.No | Command | What it does | What to expect |
|---|---|---|---|
| 36 | `slog2info` | Print the system log buffers (slogger2) | Time-stamped lines from drivers and services; start here when a driver misbehaves |
| 37 | `slog2info -w` | Print, then keep streaming new lines | Live log until Ctrl+C |
| 38 | `slog2info -b <buffer-set>` | Only some buffer sets | Lines from one driver or service |
| 39 | `timestamp "MY_EVENT"` then `cat /dev/shmem/timestamp.log` | Record a boot or run time point | `TIMESTAMP: (MY_EVENT) at … seconds` |
| 40 | `tracelogger -n0 -s10` | Kernel event trace for 10 s (needs the instrumented kernel, which the Pi image uses) | A `.kev` trace file; open it in the IDE's System Profiler |
| 41 | `traceprinter -f <file>.kev \| head` | Trace as text | One line per kernel event with a timestamp |

## 6. Devices and filesystems

| S.No | Command | What it does | What to expect |
|---|---|---|---|
| 42 | `ls /dev` | Paths registered by resource managers | `ser1`, `sd0…`, `shmem`, `null`, `random`, … Each entry is a driver process, not kernel code |
| 43 | `waitfor /dev/sd0 5` | Wait up to 5 s for a path to appear | Returns once the SD driver has registered `/dev/sd0`; boot scripts use this |
| 44 | `mount` | All mounted filesystems | The IFS, QNX6 partitions (CTI), FAT boot partition, `/dev/shmem` |
| 45 | `df -h` | Space per filesystem | The IFS shows as full: it's read-only and exactly as big as its contents |
| 46 | `mount -t dos /dev/sd0t12 /fs/sd` | Mount the FAT boot partition | `ls /fs/sd` shows `config.txt`, `ifs-rpi4.bin`, the firmware files |
| 47 | `mount_ifs -f /fs/sd/secondary.ifs -m /` | Load and mount a secondary IFS ([IFS lab](IFS-Split-Boot-Time-Lab.md)) | Its files appear under the prefix it was built with, e.g. `/ifs2` |

## 7. Network

| S.No | Command | What it does | What to expect |
|---|---|---|---|
| 48 | `ifconfig` | Network interfaces and addresses | The Ethernet interface with a `10.10.0.x` address on the lab network |
| 49 | `ping -c 3 10.10.0.1` | Reach the lab router | 3 replies |
| 50 | `netstat -rn` | Routing table | A default route through the lab router |
| 51 | `ssh qnxuser@qnxpi.local` (**laptop**) | Log in over the network (CTI image) | A shell prompt. From Windows, add `-m hmac-sha2-256` if the connection is refused |

## 8. Security and users

| S.No | Command | What it does | What to expect |
|---|---|---|---|
| 52 | `id` | Your user and groups | `uid=… gid=…`; `qnxuser` is not root |
| 53 | `pidin users` | Real, effective and saved user IDs per process | Most drivers run as root; your shell as `qnxuser` |
| 54 | `pidin -p <name> abilities` | Abilities of a process (QNX's fine-grained privileges) | Which privileged operations it may use, e.g. setting high priorities or mounting |
| 55 | `pidin ar \| grep qconn` | Is the remote-debug agent running? | On the quick-start image, a `qconn` line. Stop it with `slay qconn` outside the lab network |

To reboot as root: `shutdown` reboots by default; `shutdown -b` shuts down without rebooting.

## 9. Going deeper (expert)

| S.No | Command | What it does | What to expect |
|---|---|---|---|
| 56 | `pidin -F "%a %b %N %p %J %B"` | Choose your own columns (printf-style codes) | Same as the default list but with the short process name; the default is `"%a %b %28n %p %J %B"` |
| 57 | `pidin channels` | Message-passing channels per process | Channel IDs, flags and queue lengths: the "server side" of QNX IPC |
| 58 | `pidin -p <name> mapinfo` | Every memory mapping of a process | Code, data, stack, shared libraries and device memory with addresses |
| 59 | `pidin -p <name> signals` | Ignored and queued signals | Signal masks in hex |
| 60 | `pidin timers` | Timers owned by each process | Drivers and services with periodic timers |
| 61 | `pidin ttimes` | Start and CPU time **per thread** | Which thread of a driver does the work |
| 62 | `pidin rlimits` | Resource limits per process | Soft/hard limits (open files, stack …) |
| 63 | `pidin -p <name> backtrace` | Backtrace addresses of each thread | Useful when a process hangs; read with the matching symbols |
| 64 | `pidin syspage=hwinfo` / `=smp` / `=strings` | Other system page sections | Hardware entries from startup, multi-core info, the string table |
| 65 | `on -d <command>` | Start a command detached from your shell | Keeps running after you log out |
| 66 | `on -u 100 ksh` | Start a shell as user ID 100 | `id` shows `uid=100`; good for testing permissions |
| 67 | `slog2info -t` | Log with a thread-ID column | Tie log lines to threads in `pidin` |
| 68 | `slog2info -c -b <buffer-set>` | Clear one buffer set (root) | Next `slog2info` starts empty for that set, so a test run's lines are easy to read |
| 69 | `dumpifs -m ifs-rpi4.bin` (**build PC**) | MD5 of every file in the image | A list to compare between two builds: what really changed |
| 70 | `qcc -Vgcc_ntoaarch64le -o hello hello.c` (**build PC**) | Cross-compile a program for the Pi | An `aarch64le` QNX binary; `use -i hello` shows its build ID |

## 10. Security checks (audit your image)

Run these as root on the lab image. The last column says what a **hardened** system should show. The QNX security features come from the *QNX OS System Security Guide*: security policies (`secpol*`), abilities, pathtrust and QNX Trusted Disk (QTD).

| S.No | Check | Command | Hardened result |
|---|---|---|---|
| 71 | Is a security policy in the image? | `ls -l /proc/boot/secpol.bin` | File exists (the default policy location `secpolpush` uses) |
| 72 | Is the policy active and what does it contain? | `secpol -v` | Types and rules are listed; the boot script ran `secpolpush` **before** starting drivers |
| 73 | Are services in their own security types? | `pidin ar \| grep "on -T"` and the `.script` source | Each service started with `on -T <type>_t …`, not all in one type |
| 74 | Which processes hold which abilities? | `pidin abilities` | Each process has only the abilities it needs (e.g. only the network stack may bind privileged ports) |
| 75 | Do services run as root? | `pidin users` | Drivers and services drop to their own user IDs (e.g. started with `-U uid:gid`); few processes stay root |
| 76 | Is pathtrust on (no running of untrusted binaries)? | `mount` | Only the IFS and integrity-protected filesystems show `trusted`. procnto needs `-qt` for pathtrust |
| 77 | Test pathtrust | `cp /proc/boot/echo /data/ && on -A deny,all,inherit,untrusted_exec ksh` then `/data/echo hi` | `Operation not permitted` when pathtrust is enforced; it prints `hi` when it isn't |
| 78 | setuid files | `find / -xdev -perm -4000 -type f 2>/dev/null` | Short, known list; none on writable partitions |
| 79 | Account files protected | `ls -l /etc/passwd /etc/shadow` | `/etc/shadow` readable by root only |
| 80 | Accounts with no password | `grep -E '^[^:]+::' /etc/shadow` | No output |
| 81 | Default lab passwords changed | Try logging in as `qnxuser` / `qnxuser` | Login fails (password was changed) |
| 82 | Listening network ports | `netstat -an \| grep LISTEN` | Only what you need, e.g. SSH on 22 |
| 83 | Remote-debug and legacy services off | `pidin ar \| grep -E "qconn\|telnetd\|ftpd\|inetd"` | No output outside the lab network |
| 84 | SSH settings | `grep -E "PermitRootLogin\|PasswordAuthentication" <sshd_config>` (find it with `find / -name sshd_config`) | `PermitRootLogin no`, `PasswordAuthentication no` (keys only) |
| 85 | Secondary images verified | `.script` source: how `mount_ifs` is called | `mount_ifs -k <key.pem> -d <dll>` (RSA-SHA256 check), or `mount_ifs-auth` |
| 86 | System partition integrity | `mount` | System partition mounted read-only through **QTD** and `trusted`; data partition separate |
| 87 | Log for policy violations | `slog2info \| grep -i -E "deny\|denied\|secpol"` | No unexpected denials once the policy is final |

**Building the policy (on the target, then the build PC):**

| S.No | Step | Command | Expected |
|---|---|---|---|
| 88 | Record what the system really uses | Start `secpolgenerate` early in the boot script, run your normal workload | A generated policy appears at `/dev/secpolgenerate/policy` |
| 89 | Compile it (build PC) | `secpolcompile -o secpol.bin policy` | Binary `secpol.bin` to put into the IFS |
| 90 | Enforce it at boot | `secpolpush` as one of the first lines of `.script` | `secpol -v` shows it; resource managers start **after** it |

The [`mkqnximage`](https://qnx.com/developers/docs/8.0/com.qnx.doc.security.system/topic/manual/mkqnximage_secpol.html) VM image generator has `--secpol`, `--pathtrust` and `--qtd` options. A QNX VM on your laptop is the easiest place to see all three working before you add them to the Pi image.

## First 10 to try after your first boot

```bash
uname -a
pidin info
pidin syspage=asinfo
pidin -p 1
pidin ar
ls -l /proc/boot
mount
ls /dev
slog2info | tail -20
ifconfig
```
Then compare the output with the [20-step boot sequence](QNX-Boot-Sequence.md): each command shows the result of one of the steps.

## References

- QNX SDP 8.0 Utilities Reference (one page per command): https://www.qnx.com/developers/docs/8.0/com.qnx.doc.neutrino.utilities/topic/about.html
  - `pidin`: https://www.qnx.com/developers/docs/8.0/com.qnx.doc.neutrino.utilities/topic/p/pidin.html
  - `slay`, `hogs`, `on`, `use`, `slog2info`, `shutdown`, `timestamp`, `tracelogger`, `traceprinter`, `dumpifs`, `mkifs`, `mount_ifs`: same reference, alphabetical
- QNX OS System Security Guide (security policies, secpolgenerate, pathtrust, QTD): https://www.qnx.com/developers/docs/8.0/com.qnx.doc.security.system/topic/manual/security_policies.html
- `secpol`, `secpolgenerate`, `secpolcompile`, `secpolpush`, `procnto` (`-qt` for pathtrust): QNX SDP 8.0 Utilities Reference
- QNX Pi 4 BSP User's Guide (driver commands, FAT mount): https://www.qnx.com/developers/docs/BSP8.0/
- QNX Everywhere documentation (quick-start / CTI images, login, SSH): https://www.qnx.com/developers/docs/qnxeverywhere/
