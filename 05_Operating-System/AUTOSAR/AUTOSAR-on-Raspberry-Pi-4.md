# AUTOSAR on Raspberry Pi 4 Model B: build, boot flow and boot time

[← AUTOSAR](README.md) · Same structure as the [QNX](../QNX/Build-QNX-Image-Raspberry-Pi-4.md), [Linux](../Linux/Build-Linux-Image-Raspberry-Pi-4.md) and [Android](../Android/Build-Android-Image-Raspberry-Pi-4.md) pages

> [!WARNING]
> **Heads-up: how this content was made.** The information here is gathered from **publicly available documents**: vendor and standards documentation, open-source projects and papers, linked in each page's references. It was researched and written **with the help of Claude**, Anthropic's AI assistant. It can contain mistakes or be out of date, so check the linked original sources before you rely on it, especially for hardware steps marked ⛔ and for security decisions.

AUTOSAR is not an operating system you flash. It is a **software architecture standard** with two platforms, and they fit the Pi 4 differently:

| | **Adaptive Platform (AP)** | **Classic Platform (CP)** |
|---|---|---|
| Runs on | A POSIX OS (Linux, QNX) on a multi-core application processor | An AUTOSAR OS (OSEK-based) on a microcontroller |
| Configured | Partly at run time: manifests, service discovery | Fully at build time: one static image |
| On the Pi 4 | **Yes**: Linux + an Adaptive stack (Part 1) | **Only as a simulation**: Trampoline OS as a Linux process (Part 2). Real Classic belongs on the [STM32 Discovery](../../01_Home-Lab/07-STM32-Discovery.md) |

The production stacks (Vector MICROSAR, Elektrobit, ETAS…) are licensed. Everything on this page uses **open-source, educational** implementations, which show the *structure and boot flow*, not a certified product.

![AUTOSAR on Raspberry Pi 4: Adaptive boot flow and Classic startup order](AUTOSAR_Pi4_Boot_Flow.png)

## What you need

| Item | Notes |
|---|---|
| Raspberry Pi 4 Model B, 2 GB or more | Building C++ on the Pi needs some RAM; add swap on a 2 GB board |
| microSD card with **Raspberry Pi OS Lite (64-bit)** | Written with Raspberry Pi Imager; enable SSH in the Imager settings. A [Buildroot image](../Linux/Build-Linux-Image-Raspberry-Pi-4.md) also works if you add CMake, a C++ toolchain and the libraries below |
| USB-UART on pins 8/10/6 (cable C10/C11) | For the boot-time lab |
| Laptop with Python + `pyserial` | Runs [`boot_times.py`](../boot-timing/boot_times.py) |

---

## Part 1: Adaptive AUTOSAR on Linux

### A1. Prepare Raspberry Pi OS

Serial console for the lab: on the FAT boot partition, `config.txt` gets `enable_uart=1`, and `cmdline.txt` must contain `console=serial0,115200` ([config.txt](https://www.raspberrypi.com/documentation/computers/config_txt.html)).

```bash
sudo apt update && sudo apt full-upgrade -y
sudo apt install -y build-essential cmake git libgtest-dev libpugixml-dev \
                    libcurl4-openssl-dev libjsoncpp-dev
```

### A2. Build the educational Adaptive platform

The **Adaptive-AUTOSAR** project by GitHub user *langroodi* (MIT licence) is a simulated Adaptive Platform for Linux, written for learning. It implements AUTOSAR interfaces in C++14 with CMake. Its README lists GCC 11.2 / Clang 14, GoogleTest, pugixml, libcurl and JsonCpp, plus three helper libraries by the same author ([Adaptive-AUTOSAR](https://github.com/langroodi/Adaptive-AUTOSAR)).

```bash
sudo git clone --recurse-submodules https://github.com/langroodi/Adaptive-AUTOSAR.git /opt/Adaptive-AUTOSAR
sudo chown -R $USER /opt/Adaptive-AUTOSAR && cd /opt/Adaptive-AUTOSAR
cmake -DCMAKE_BUILD_TYPE=Release -S . -B build     # the README pins x86 gcc-11 paths; on the Pi use the default compiler
cmake --build build -j4
cd build && ctest --output-on-failure; cd ..
```

The project's README builds on x86-64 Linux; it doesn't mention the Pi. If CMake can't find a dependency on Raspberry Pi OS, install it from `apt` or build the version the README names.

### A3. Run it

```bash
./build/adaptive_autosar ./configuration/execution_manifest.arxml \
  ./configuration/extended_vehicle_manifest.arxml \
  ./configuration/diagnostic_manager_manifest.arxml \
  ./configuration/health_monitoring_manifest.arxml
```
The program reads the **manifests** (ARXML) and starts its platform parts. Per its README, it then asks for a Volvo Extended Vehicle API key and an OAuth 2.0 test token for its cloud demo. I haven't checked what happens without valid ones.

Look at the `configuration/*.arxml` files: the **execution manifest** is what Execution Management reads to know what to start and in which order.

### A4. Optional: SOME/IP

Adaptive applications talk service-oriented, usually over **SOME/IP**. The open-source **vsomeip** (COVESA) builds on the Pi (CMake + Boost) and has hello-world examples. Run a service on the Pi and a client on Pi-2 over the lab network, and watch it in Wireshark (SOME/IP dissector).

### How the Adaptive platform boots

AUTOSAR's *Explanation of Adaptive Platform Design* (R24-11, chapter *Execution Management*) gives this order ([AUTOSAR_AP_EXP_PlatformDesign](https://autosar.org/fileadmin/standards/R24-11/AP/AUTOSAR_AP_EXP_PlatformDesign.pdf)):

| Step | What happens | In this lab |
|---|---|---|
| ①–③ Machine boot | Firmware, kernel, OS start-up | Pi firmware → Linux → systemd ([Linux page](../Linux/Build-Linux-Image-Raspberry-Pi-4.md#how-linux-boots-on-the-pi-4)) |
| ④ **Execution Management (EM)** | The OS starts EM as the platform's **initial process** | `adaptive-autosar.service`, marker `MARK_EM_START` |
| ⑤ **Platform Foundation** | EM starts the platform's own processes (functional clusters): State Management, Platform Health Management, Diagnostics, Communication … | Inside `adaptive_autosar` |
| ⑥ **Applications** | EM starts the Adaptive Applications. The **Machine Manifest** and the dependencies in each **Execution Manifest** set the order | `configuration/*.arxml` |
| ⑦ **State changes** | **State Management** decides which Function Group states are active. EM starts or stops the processes that belong to them | Machine state *Startup* → *Running* |
| (security) | Optional **authenticated start**: from a trust anchor, EM checks applications before starting them; the OS must first verify EM itself | Not on a Pi without secure boot |

### Lab: when is the Adaptive platform up?

**Goal:** measure power-on → EM start, and see how **systemd ordering** delays or advances it.

| Variant | Unit ordering | Expect |
|---|---|---|
| **A. default** | `After=network-online.target` (as shipped) | EM waits for the network (DHCP) |
| **B. early** | `DefaultDependencies=no`, `After=local-fs.target` | EM starts much earlier; it must then cope with the network coming up later |

Files in [`pi4-lab/adaptive/`](pi4-lab/adaptive/):
- [`adaptive-autosar.service`](pi4-lab/adaptive/adaptive-autosar.service): starts EM; marks `EM_START` and `EM_RUNNING`. Variant B is the commented `[B]` lines.
- [`bootmark.service`](pi4-lab/adaptive/bootmark.service): marks `FULL_READY` when multi-user is reached.
- `bootmark` itself is the [Linux lab's `bootmark.c`](../Linux/boot-time-lab/bootmark.c).

```bash
# on the Pi
gcc -O2 -o bootmark <repo>/05_Operating-System/Linux/boot-time-lab/bootmark.c && sudo install bootmark /usr/local/bin/
sudo cp adaptive-autosar.service bootmark.service /etc/systemd/system/
sudo install -m 600 /dev/null /etc/adaptive-autosar.env      # VCC_API_KEY=... VCC_TOKEN=... (root-only, never in git)
sudo systemctl daemon-reload && sudo systemctl enable adaptive-autosar bootmark
echo uart_2ndstage=1 | sudo tee -a /boot/firmware/config.txt
```
```bash
# on the laptop
python boot_times.py --port COM5 --label em-default --runs 10 --end EM_RUNNING
# edit the unit to variant B on the Pi, daemon-reload, then:
python boot_times.py --port COM5 --label em-early --runs 10 --end EM_RUNNING
python boot_times.py --compare
```
On the Pi, `systemd-analyze critical-chain adaptive-autosar.service` shows what EM waited for.

| Marker (ms from T0, median) | A. default | B. early |
|---|---|---|
| EM_START | | |
| EM_RUNNING | | |
| FULL_READY | | |

---

## Part 2: Classic AUTOSAR startup order (simulated on the Pi)

### How a Classic ECU starts

| Step | What happens |
|---|---|
| ① Reset → **C startup code** | Stack, `.data` / `.bss`, then `main()` |
| ② **`EcuM_Init()`** (StartPreOS) | The first API called from `main()`. Sets up interrupts and runs the early driver init lists (MCU, port, …) ([Initialization sequence of an AUTOSAR ECU](https://abhishek-anand.medium.com/initialization-sequence-of-an-autosar-ecu-1-d9a75a625258); Vector's DaVinci Configurator manual calls these *Driver Init List 0* and *1*: [Arrange startup calls](https://help.vector.com/davinci-configurator-classic/en/6.3/user-manual/configuration/initialization/initialization.html)) |
| ③ **`StartOS()`** | The AUTOSAR OS (OSEK-based) starts and never returns |
| ④ **`EcuM_StartupTwo()`** (StartPostOS) | Called from the first OS task: `SchM_Init`, `BswM_Init` |
| ⑤ **BswM** | Initialises the rest of the BSW (CanIf, PduR, Com, Dcm, NvM …), then `Rte_Start` |
| ⑥ **Runnables** | Cyclic and event-triggered tasks run the application's runnables |

The authoritative text is AUTOSAR's *Specification of ECU State Manager* (CP), chapter "STARTUP Phase".

### Simulate it with Trampoline

**Trampoline** is an open-source static RTOS whose API follows **OSEK/VDX OS and AUTOSAR OS 4.2**. Its **POSIX target** runs the OS inside a Linux process, with a helper process called **ViPER** that emulates the timer ([Trampoline](https://github.com/TrampolineRTOS/trampoline)). [`pi4-lab/classic-trampoline/`](pi4-lab/classic-trampoline/) has an OIL file and C file that print the startup order above. The OS part is real Trampoline; the BSW calls are only printed.

```bash
git clone https://github.com/TrampolineRTOS/trampoline.git
cd trampoline/goil/makefile-unix && ./build.py && export PATH=$PATH:$PWD     # builds the OIL compiler goil
cd ../../viper && make && export VIPER_PATH=$PWD                             # timer emulator for the POSIX target
cd ../.. && cp -r <repo>/05_Operating-System/AUTOSAR/pi4-lab/classic-trampoline ./ecu_startup && cd ecu_startup
goil --target=posix/linux --templates=../goil/templates/ ecu_startup.oil   # generates the OS config + make.py
./make.py && ./ecu_startup_exe
```
Expected output: steps `[1]`…`[8]` in the order of the table, with `Task10ms` running three times before shutdown.

⚠ **Not tested in this repo:** the goil build was not run here. The files copy the structure of Trampoline's own `examples/posix/periodic`. If `goil` reports an OIL error, compare with that example first. Trampoline says its POSIX target is tested on Linux and macOS. On the Pi (arm64 Linux) it should behave the same, but you can also run it on your laptop's WSL or VirtualBox Linux.

For a **real** Classic ECU with real CAN, use the STM32 Discovery ([Home Lab guide 7](../../01_Home-Lab/07-STM32-Discovery.md)), with the Pi 4 as the tester on the CAN bus ([guide 5](../../01_Home-Lab/05-CAN-and-Automotive-Network.md)).

## Troubleshooting

| Symptom | Likely cause | Fix |
|---|---|---|
| CMake can't find GTest / pugixml / jsoncpp | Package missing, or a different version | `apt` packages above; else build the version in the project README |
| Compiler runs out of memory on a 2 GB Pi | Parallel C++ build | `cmake --build build -j1`, add swap |
| Service starts and exits at once | It's waiting for the key/token prompt | Check `journalctl -u adaptive-autosar`; fill `/etc/adaptive-autosar.env`, or run it by hand first (A3) |
| No `MARK_*` lines on the laptop | Console not on serial0, or `bootmark` missing | `console=serial0,115200` in `cmdline.txt`; `ls -l /usr/local/bin/bootmark` |
| `goil: command not found` | PATH not set in this shell | Re-export PATH, or add it to `~/.bashrc` |

## Security checklist

- [ ] API keys and tokens only in a root-owned `chmod 600` env file, never in the repo or the unit file.
- [ ] Run lab services as an unprivileged user (`User=`, `NoNewPrivileges=yes`, `ProtectSystem=strict` in the unit) once they work.
- [ ] Keep SOME/IP and DoIP traffic on the isolated lab network: neither has authentication by default.
- [ ] Production Adaptive platforms add authenticated start (trust anchor → EM → apps), Identity and Access Management and IDS. See the [AUTOSAR security notes](README.md).

## References

- AUTOSAR, *Explanation of Adaptive Platform Design* (R24-11), chapter *Execution Management*: https://autosar.org/fileadmin/standards/R24-11/AP/AUTOSAR_AP_EXP_PlatformDesign.pdf
- AUTOSAR, *Specification of ECU State Manager* (Classic Platform): https://www.autosar.org/fileadmin/standards/R23-11/CP/AUTOSAR_CP_SWS_ECUStateManager.pdf
- Adaptive-AUTOSAR (educational, MIT): https://github.com/langroodi/Adaptive-AUTOSAR
- COVESA vsomeip: https://github.com/COVESA/vsomeip
- Trampoline RTOS (OSEK/VDX, AUTOSAR OS 4.2; POSIX target): https://github.com/TrampolineRTOS/trampoline
- Raspberry Pi `config.txt`: https://www.raspberrypi.com/documentation/computers/config_txt.html
