# How to learn QNX internals step by step (BSP source + closed parts)

[← QNX](README.md) · Background: [What is open and what is closed](QNX-Source-Availability.md) · Tools: [Command reference](QNX-Commands.md) · [Boot sequence](QNX-Boot-Sequence.md)

> [!WARNING]
> **Heads-up: how this content was made.** The information here is gathered from **publicly available documents**: vendor and standards documentation, open-source projects and papers, linked in each page's references. It was researched and written **with the help of Claude**, Anthropic's AI assistant. It can contain mistakes or be out of date, so check the linked original sources before you rely on it, especially for hardware steps marked ⛔ and for security decisions.

Two tracks, best done in parallel on the Pi 4:

| Track | What you learn from | What you get out of it |
|---|---|---|
| **A. The BSP source** (🟡 source available) | Startup code and drivers you can read, change and rebuild | How a board is brought up: memory map, interrupts, timers, system page, drivers |
| **B. The closed parts** (🔴) | Documentation, headers, small programs you write, and observing the running system | How the kernel, message passing, resource managers, scheduling and security really behave |

**Before you start:** Route C of [Build a QNX image](Build-QNX-Image-Raspberry-Pi-4.md#route-c-build-the-boot-image-yourself-with-the-bsp) works (you can build `ifs-rpi4.bin` and boot it), and the serial console (cable C10) is connected.

---

## Track A: study and change the BSP code (for your board only)

### A1. Keep a pristine copy in a **private** local Git repo

```bash
cd $BSP_ROOT_DIR
git init && git add -A && git commit -m "pristine Pi 4 BSP <version from the release notes>"
```
Every change you make is now a clean `git diff`. **Keep this repo local or private.** It contains QNX's licensed source; never push it to GitHub or into Knowledge-Nexus (see A10).

### A2. Map the tree

```bash
cd $BSP_ROOT_DIR
ls                                    # images/, src/, prebuilt/ (and install/ after make)
find src -maxdepth 4 -type d | head -60
ls src/hardware/startup/boards/bcm2711/rpi4      # the Pi 4 board startup
ls images                                         # rpi4.build, Makefile
```
The QNX BSP guide gives the startup source location as `$BSP_ROOT_DIR/src/hardware/startup/boards/bcm2711` (common) and `.../bcm2711/rpi4` (Pi 4 board). Write down for yourself which folder holds what.

### A3. Read the board startup (boot steps 7–9)

```bash
cd $BSP_ROOT_DIR/src/hardware/startup/boards/bcm2711/rpi4
grep -n "init_\|add_\|callout\|print_syspage\|kprintf" *.c
```
In `main()` you'll see the startup program set up RAM, interrupts, the timer, caches and CPUs, then build the system page. Match each call to a section on the running Pi:

| In the startup source | On the running Pi |
|---|---|
| RAM / memory setup | `pidin syspage=asinfo` |
| Interrupt controller setup | `pidin syspage=intrinfo` |
| Timer / clock setup | `pidin syspage=qtime` |
| CPU / cache setup | `pidin syspage=cpuinfo`, `pidin syspage=cacheattr` |
| Callouts | `pidin syspage=callout` |

This is the most valuable exercise in the BSP: you see **how the system page you query was written**.

### A4. First change: your own startup message

In the board's `main()`, add one line where the startup prints its other messages:
```c
kprintf("Knowledge-Nexus: hello from my startup\n");   /* kprintf() is the startup library's printf */
```
```bash
cd $BSP_ROOT_DIR && make                  # rebuilds startup + the IFS
cp images/ifs-rpi4.bin /media/$USER/<card>/
```
Boot and see your line on the serial console. You've changed boot step 7.

### A5. Change behaviour without code: the buildfile

Edit `images/rpi4.build`, rebuild and boot each time:
- **More startup output:** `startup-bcm2711-rpi4 -v` → `-vvv`. More of the system page is printed during boot.
- **Remove a driver** from the `.script` and the file list (e.g. the network driver). What disappears from `ls /dev` and `pidin ar`? What still works? This shows that drivers are **just processes**.
- **Add `display_msg` lines** to see where the script spends time (see the [IFS lab](IFS-Split-Boot-Time-Lab.md)).

### A6. Rebuild one driver from source

```bash
cd $BSP_ROOT_DIR
grep -rl "devb-sdmmc-bcm2711\|sdmmc" src --include=Makefile | head     # find the driver's folder
```
Add a log line in the driver's initialisation, e.g. `slogf(…)` or the logging call the driver already uses. Rebuild with `make` in that folder or at the BSP root, rebuild the IFS and boot. `slog2info` shows your line. You now know the **edit → build → IFS → boot → verify** loop for drivers.

### A7. Write your own "driver": a resource manager

[`learn-internals/hello_resmgr.c`](learn-internals/hello_resmgr.c) registers `/dev/hello` and answers `read()`. This is how every QNX driver and filesystem is structured: a process that receives POSIX messages.
```bash
cd learn-internals && make                         # on the build PC
scp hello_resmgr root@<pi>:/tmp/                   # or add it to the buildfile
# on the Pi, as root:
/tmp/hello_resmgr &
ls -l /dev/hello && cat /dev/hello
pidin -p hello_resmgr threads                      # its thread waits in RECEIVE
```
Then put it into the IFS and start it from the `.script`, like the BSP drivers.

### A8. Compare with a real BSP driver

Open the serial or SD driver source next to `hello_resmgr.c`. Find the same building blocks: `resmgr_attach()` or the driver framework's equivalent, the message loop, the interrupt attach (`InterruptAttach*`). Note where the hardware registers are touched.

### A9. Measure what your changes cost

Use `bootmark` / `display_msg` markers and the [IFS lab](IFS-Split-Boot-Time-Lab.md) to measure each change. A good BSP engineer knows the boot-time cost of every line.

### A10. What you may publish and what you may not

| ✅ OK to publish (your own work) | ❌ Keep private (QNX-licensed) |
|---|---|
| Your own programs (`hello_resmgr.c`, `msg_pingpong.c`, `bootmark.c`) | BSP source files, even modified |
| Your notes, diagrams and measurements written in your own words | `git diff` patches of BSP files (they contain QNX's lines) |
| Buildfile lines you wrote yourself (like the lab skeletons) | Built binaries: `ifs-rpi4.bin`, drivers, startup |
| Commands and their output from your own Pi | SDP files, headers, libraries, documentation copies |

Keep BSP patches in a private place (e.g. `~/private/qnx-rpi4/`), not in this repo.

---

## Track B: learn the closed parts from the docs and the live system

### B1. Read the documentation in this order

| # | Document (QNX SDP 8.0 docs) | Read for |
|---|---|---|
| 1 | **System Architecture** guide | Microkernel, threads and scheduling, **message passing**, priority inheritance, process manager, resource managers, the IFS |
| 2 | **Getting Started with the QNX OS** | The "why" with examples: message passing, pulses, clocks and timers, resource managers |
| 3 | **Programmer's Guide** | Writing resource managers, processes, threads, `name_attach()` |
| 4 | **Building Embedded Systems** | Boot process, startup programs, buildfiles, `mkifs` |
| 5 | **QNX OS System Security Guide** | Security policies, abilities, pathtrust, QTD |
| 6 | **Boot Optimization Guide** | Boot stages and how to measure them |

Read one chapter, then do the matching experiment below the same day.

### B2. Read the headers, the "source" you do have

On the build PC, in `$QNX_TARGET/usr/include`:

| Header | What it tells you |
|---|---|
| `sys/neutrino.h` | Every kernel call: `MsgSend`, `MsgReceive`, `ChannelCreate`, `InterruptAttach`, `ClockCycles` … |
| `sys/syspage.h` | The system page structures you saw in A3 |
| `sys/iofunc.h`, `sys/dispatch.h`, `sys/resmgr.h` | The resource-manager framework |
| `sys/procmgr.h` | Process manager features, including abilities |

### B3. See the structure of the running system

```bash
pidin family          # who started whom: procnto -> drivers -> your shell
pidin ar              # every driver and service with its options
ls /dev               # every entry is registered by a process, not by kernel code
pidin channels        # message-passing channels: the "server side" of each process
pidin -p ksh fds      # your shell's connections to resource managers
```
Draw a diagram of the processes and who talks to whom. This replaces "reading the kernel source" with "reading the system".

### B4. Measure message passing yourself

[`learn-internals/msg_pingpong.c`](learn-internals/msg_pingpong.c) runs a server thread and a client in one program and measures one send/receive/reply round trip:
```bash
./msg_pingpong 200000                      # prints microseconds per round trip
./msg_pingpong 50000000 &                  # long run in the background
pidin -p msg_pingpong threads              # client in SEND/REPLY, server in RECEIVE
```
Compare the number with a Linux pipe or Unix-socket round trip on Pi-2, and work out from B1 why QNX can afford to route every driver call through messages.

### B5. See priority inheritance happen

```bash
on -p 30 ./msg_pingpong 50000000 &
pidin -p msg_pingpong threads              # watch the server thread's priority
```
While it serves the priority-30 client, the server thread runs at the client's priority. The System Architecture guide explains this under *Priority inheritance and messages*. This is how QNX avoids priority inversion through servers.

### B6. Watch a resource manager answer messages

```bash
/tmp/hello_resmgr &
while true; do cat /dev/hello > /dev/null; done &
pidin -p hello_resmgr threads              # RECEIVE most of the time, briefly READY/RUNNING
```
Every `open`/`read`/`close` of `/dev/hello` is a message from `cat` to your process.

### B7. Trace the kernel

```bash
tracelogger -n0 -s5 &                      # 5-second kernel trace (the Pi image uses the instrumented kernel)
cat /dev/hello
```
Open the `.kev` file in the IDE's **System Profiler**, or dump it with `traceprinter`. Find the `MsgSend`, `MsgReceive` and `MsgReply` events between `cat` and `hello_resmgr`, and the thread state changes. You now **see** the closed kernel working.

### B8. Observe the security model

```bash
pidin abilities                            # which privileges each process holds
pidin users                                # who runs as root
```
Then follow the security part of the [command reference](QNX-Commands.md#10-security-checks-audit-your-image). Run `secpolgenerate` to record which abilities your own programs really use, and compare with what they hold.

### B9. Compare with Linux (write it up)

| Topic | QNX (what you observed) | Linux (Pi-2) |
|---|---|---|
| Where drivers run | Separate processes (`pidin ar`) | In the kernel (`lsmod`) |
| How a `read()` reaches a driver | Message to a resource manager | System call into kernel code |
| What a driver crash does | That process dies; restart it | Kernel oops or panic |
| Priority through services | Inherited by the server thread (B5) | Not for normal syscalls; RT-mutex PI only for futexes |
| Fine-grained privileges | Abilities + security policy | Capabilities + LSM (SELinux/AppArmor) |

Write your findings into your own notes in this repo, in your own words. That's publishable.

### B10. Where to stop

Reverse-engineering QNX binaries is restricted by the licence. Read the QNX Everywhere / SDP licence before you disassemble anything. Everything in B1–B9 needs no reverse engineering at all.

---

## Milestones

- [ ] A3: I can point to the startup code that creates each system-page section
- [ ] A4: My own message prints during boot
- [ ] A6: I rebuilt a driver and saw my log line
- [ ] A7/B6: My resource manager answers `cat /dev/hello`, and I can explain each message
- [ ] B4: I measured a message round trip and compared it with Linux
- [ ] B5: I saw priority inheritance in `pidin`
- [ ] B7: I found MsgSend/MsgReceive/MsgReply in a kernel trace
- [ ] B8: I know which abilities each of my processes really needs

## References

- QNX SDP 8.0 documentation (System Architecture, Getting Started with the QNX OS, Programmer's Guide, Building Embedded Systems, Security Guide, Boot Optimization Guide): https://www.qnx.com/developers/docs/8.0/
- `MsgReceive()` (returns `rcvid_t`; 0 = pulse): https://qnx.com/developers/docs/8.0/com.qnx.doc.neutrino.lib_ref/topic/m/msgreceive.html
- `iofunc_read_verify()`: https://www.qnx.com/developers/docs/8.0/com.qnx.doc.neutrino.lib_ref/topic/i/iofunc_read_verify.html
- QNX Pi 4 BSP User's Guide (startup source location, driver commands): https://www.qnx.com/developers/docs/BSP8.0/
- `pidin`, `tracelogger`, `traceprinter`, `on`: QNX SDP 8.0 Utilities Reference
