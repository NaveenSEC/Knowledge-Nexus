# 7 · STM32 Discovery / IoT board lab

[← Home Lab](README.md) · Code: [ProgramC topic 20 (embedded C)](../08_ProgramC/src/20_embedded_c.c), [topic 17 (bits)](../08_ProgramC/src/17_bit_manipulation.c)

"Discovery" kits differ a lot. Check yours on the label and use the table below to see which exercises apply. Tell me the exact model to get pin-exact steps.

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
| 10 | On TrustZone kits (U5/L5): build the secure/non-secure template; call a secure function from the non-secure app | TrustZone-M, like the TEE topics |

⛔ **Never set RDP Level 2 on a learning board.** It disables debug permanently, and the board can never be reprogrammed through SWD again.

## Results

| Check | Result |
|---|---|
| Register-level blink works | |
| Board frames visible in `candump` on Pi-2 | |
| UDS 0x22 answered by the board | |
| RDP Level 1 blocked flash read, Level 0 restored | |
