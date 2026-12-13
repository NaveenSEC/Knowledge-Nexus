# 7 · STM32 Discovery lab: B-U585I-IOT02A (Cortex-M33 + TrustZone)

[← Home Lab](README.md) · Code: [ProgramC topic 20 (embedded C)](../08_ProgramC/src/20_embedded_c.c), [topic 17 (bits)](../08_ProgramC/src/17_bit_manipulation.c)

## Your board: B-U585I-IOT02A ("Discovery kit for IoT node")

| Item | Value |
|---|---|
| MCU | **STM32U585AII6Q**: Arm **Cortex-M33** (Armv8-M Mainline) with **TrustZone**, DSP, FPU, MPU, up to **160 MHz** |
| Memory | **2 MB flash** (two banks, ECC), **786 KB SRAM** on chip; on the board 512-Mbit Quad-SPI flash, 64-Mbit Octo-SPI PSRAM, 256-Kbit I2C EEPROM |
| Security | TrustZone with securable memories and peripherals; secure boot entry and secure hide area; two AES coprocessors (one DPA-resistant, "SAES"); DPA-resistant **PKA**; **HASH**; true RNG (NIST SP800-90B); on-the-fly decryption for Octo-SPI; hardware unique key (HUK); readout protection with password-protected debug; active tamper; 96-bit unique ID; 512 bytes OTP. ST lists **SESIP3** and **PSA Level 3** certification targets for the MCU |
| Connectivity | Wi-Fi 802.11 b/g/n module (MXCHIP), Bluetooth LE (ST), USB Type-C (FS), **CAN FD controller in the MCU** (no CAN transceiver on the board) |
| Sensors | 2 digital microphones, temperature/humidity, magnetometer, accelerometer + gyroscope, pressure, time-of-flight/gesture, ambient light |
| Debug | On-board **STLINK-V3E**: SWD debug, flashing, virtual COM port |
| Expansion | Arduino Uno V3, 2× STMod+, Pmod, camera connector |
| Documents | Board user manual **UM2839**; STM32U585 datasheet and reference manual (RM0456) on st.com |
| Software | STM32CubeIDE + STM32CubeU5 (HAL, examples, TrustZone templates, TF-M application); also supported by **Zephyr** with secure and non-secure build targets |

All 14 exercises below apply to your board, including the TrustZone ones.

### Other Discovery kits (for reference)

| Kit (examples) | MCU | CAN | HW crypto / RNG | TrustZone-M | Notes |
|---|---|---|---|---|---|
| B-L475E-IOT01A ("IoT node") | STM32L475 (Cortex-M4) | CAN peripheral, needs transceiver | RNG | no | Wi-Fi, BLE, sensors |
| B-U585I-IOT02A ("IoT node") | STM32U585 (Cortex-M33) | FDCAN, needs transceiver | AES/PKA/HASH, RNG | **yes** | Best for security labs |
| STM32F4-Discovery / F407 | STM32F407 (M4) | 2× CAN, needs transceiver | RNG | no | Very common, cheap |
| STM32F769I-DISCO / H7 kits | F7 / H7 | CAN / FDCAN | some have CRYP/HASH | no | Display kits |

## Setup

1. Install **STM32CubeIDE** (includes the compiler, debugger and ST-LINK drivers) and **STM32CubeProgrammer**.
2. Plug the board in via the ST-LINK USB. In CubeProgrammer: connect → **read the full flash to a .hex backup** before changing anything.
3. New project → choose your board → generate code. Build (hammer) and debug (bug icon).

## Exercises

| # | Exercise | Connects to |
|---|---|---|
| 1 | Blink the user LED with **registers only** (RCC clock enable, GPIO MODER, ODR/BSRR), then with HAL. Compare. | ProgramC topic 20 `gpio_init_output` |
| 2 | UART "hello" to the ST-LINK virtual COM port; print a counter every second with a SysTick timer | Serial console habits |
| 3 | Run ProgramC topics 15–17 on the board (ring buffer, bit fields, CRC). Print `[ok]` lines over UART | Same C, no OS |
| 4 | **CAN node**: add a transceiver (e.g. SN65HVD230, 3.3 V), join the [lab CAN bus](05-CAN-and-Automotive-Network.md) at 500 kbit/s, send a "wheel speed" frame every 10 ms | Real ECU on the bus |
| 5 | Make it a **UDS responder** for 0x22 (read VIN) on 0x7E0/0x7E8, then talk to it with `uds_lab.py tester` | Diagnostics on a real MCU |
| 6 | Add a **SecOC-style MAC** to exercise 4 using the board's AES/CMAC (or a small C CMAC), verify on Pi-2 | Message authentication |
| 7 | Read the **hardware RNG** and test it with `ent`/`dieharder` on the laptop | Randomness quality |
| 8 | FreeRTOS: two tasks (CAN TX, UART log) + a queue; measure jitter on the logic analyser | RTOS basics, AUTOSAR OS ideas |
| 9 | **Readout protection**: set **RDP Level 1** in CubeProgrammer, try to read flash (blocked), then regress to Level 0 (this **erases** flash) | Debug/flash protection |
| 10 | **TrustZone template**: build ST's TrustZone-enabled template for this board (secure + non-secure projects); call a secure function from the non-secure app through a non-secure-callable (NSC) veneer | TrustZone-M, like the TEE topics |
| 11 | **See the two worlds in the memory map**: with TrustZone on, the same flash and SRAM appear at a Non-secure alias (`0x0800_0000`, `0x2000_0000`) and a Secure alias (`0x0C00_0000`, `0x3000_0000`); peripherals at `0x4000_0000` (NS) and `0x5000_0000` (S). Read `SAU_CTRL` (`0xE000EDD0`) in the debugger and try reading a secure address from non-secure code: it faults | [Arm core internals](../15_Arm-Profiles/Arm-Core-Internals.md) |
| 12 | **Hardware crypto**: AES-GCM with the AES unit, SHA-256 with HASH, ECDSA P-256 sign/verify with PKA; compare results with the [crypto labs](../06_Cryptography/) on the laptop and time each with `DWT_CYCCNT` | Crypto on an MCU, SHE/HSM ideas |
| 13 | **TF-M**: build the Trusted Firmware-M application from STM32CubeU5 (or Zephyr's secure/non-secure targets) and call its PSA Crypto API from the non-secure side | PSA Certified, secure boot + secure services |
| 14 | **Secure boot chain**: study the secure boot entry, the secure hide protection area and the boot flow used by TF-M / ST's secure boot (SBSFU-style); draw it next to the [Q6A secure boot flow](../02_Development-Boards/Dragon-Q6A-QCS6490/Secure-Boot-and-APDP/Secure-Boot-Flow.md) | Chain of trust on an MCU |

⛔ **Never set RDP Level 2 on a learning board.** It disables debug. The STM32U5 can leave Level 2 only through a password-protected regression, and only if an OEM password was provisioned **before**. Don't experiment with it.

⚠ **TrustZone option byte (`TZEN`) and RDP Level 0.5:** with `TZEN=1` the device gains RDP Level 0.5 (secure side locked, non-secure debug allowed). Turning TrustZone **off** again requires an RDP regression, which **erases the flash**. Read ST's how-to for your CubeProgrammer version before you change `TZEN`, and back up the flash first.

## Results

| Check | Result |
|---|---|
| Register-level blink works | |
| Board frames visible in `candump` on Pi-2 | |
| UDS 0x22 answered by the board | |
| RDP Level 1 blocked flash read, Level 0 restored | |
| Non-secure app called a secure function (exercise 10) | |
| Secure address read from non-secure code faulted (exercise 11) | |
| AES/HASH/PKA results match the laptop (exercise 12) | |
