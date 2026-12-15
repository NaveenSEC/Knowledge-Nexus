# 05 · MCAL, I/O, Complex Drivers and libraries

[← Memory stack](04-Memory-Stack.md) · Next: [HSM integration](06-HSM-Integration.md)

> [!WARNING]
> **Heads-up: how this content was made.** Paraphrased from public AUTOSAR SWS documents (Mcu, Port, Dio, Adc, Pwm, Icu, Ocu, Gpt, Wdg, Spi, I2C, Crypto) **with the help of Claude** (Anthropic's AI assistant), 15 Dec 2026. MCAL implementations come from the silicon vendor (NXP, Infineon, Renesas, ST, TI); their user manuals are often NDA and are not used here.

## 1. MCAL drivers

| Driver | Does | Typical init / main APIs | Security / safety notes |
|---|---|---|---|
| **Mcu** | **Clock tree (PLL, dividers)**, RAM sections init, reset reason, low-power modes, performing reset | `Mcu_Init`, `Mcu_InitClock`, `Mcu_GetPllStatus`, `Mcu_DistributePllClock`, `Mcu_GetResetReason`, `Mcu_PerformReset`, `Mcu_SetMode` | Clock monitoring detects clock glitching; check reset reason for unexpected resets (fault injection). There is **no separate clock driver** in AUTOSAR: clocks belong to Mcu |
| **Port** | Pin muxing, direction, pull-ups, drive strength | `Port_Init`, `Port_SetPinDirection` | **Lock pin configuration** after init where the hardware allows; JTAG/SWD pins: configure as GPIO in production if debug is closed in software |
| **Dio** | Read/write channels, ports, groups | `Dio_ReadChannel`, `Dio_WriteChannel` | – |
| **Adc** | Groups, conversions, triggers | `Adc_StartGroupConversion` | Voltage monitoring for glitch detection (if the HW offers it) |
| **Pwm / Icu / Ocu** | PWM output, input capture, output compare | `Pwm_SetDutyCycle`, `Icu_GetTimeElapsed` | – |
| **Gpt** | Timers, notifications, wakeup | `Gpt_StartTimer` | Random delays for countermeasures use Gpt + TRNG |
| **Wdg** | Internal watchdog | `Wdg_SetTriggerCondition` | Window watchdog |
| **Spi** | Channels, jobs, sequences; sync/async | `Spi_SetupEB`, `Spi_AsyncTransmit` | Link to **external secure element / external HSM**; protect the bus ([SPI protection](../17_Automotive-IVI-Unit/03-Security.md)) |
| **I2C** (R24-11) | I2C driver | – | Often used for secure elements / TPMs |
| **Can / CanXL / Lin / Fr / Eth** | Bus controllers | `Can_Write`, `Eth_Transmit` | Hardware filters, MACsec offload in Eth (R25-11 rework) |
| **Mem** (Fls/Eep legacy) | Memory devices | `Mem_Read`, `Mem_Write`, `Mem_Erase` | Code flash: keep write/erase disabled except in FBL/update context |
| **CorTst / RamTst / FlsTst** | Self tests | – | Safety; can also detect some faults |
| **Crypto** | Crypto primitives in SW or **forwarding to HSM** | `Crypto_ProcessJob`, `Crypto_KeyElementSet`, `Crypto_KeySetValid`, `Crypto_RandomSeed` | Main interface to the HSM, see [06](06-HSM-Integration.md) |

## 2. Typical init order (EcuM driver init lists)

```mermaid
flowchart LR
    A["Det_Init / Dem_PreInit"] --> B["Mcu_Init → Mcu_InitClock → wait PLL lock → Mcu_DistributePllClock"]
    B --> C["Port_Init → Dio"]
    C --> D["Gpt_Init, Wdg_Init"]
    D --> E["StartOS"]
    E --> F["Spi_Init, Can_Init, Eth_Init, Mem_Init / Fls_Init"]
    F --> G["Crypto_Init (waits for HSM ready)"]
    G --> H["CryIf_Init → Csm_Init → KeyM_Init"]
    H --> I["NvM_ReadAll → SecOC_Init, IdsM_Init"]
```

## 3. I/O hardware abstraction and Complex Drivers

- **IoHwAb** (ID 254, no standard prefix): maps ECU signals (e.g. "brake pedal switch") to MCAL channels; generated per project.
- **Complex Drivers (CDD)**: anything that needs direct hardware access or isn't standardised. Security examples:
  - HSM extensions not covered by the Crypto driver API (secure-boot status read-out, lifecycle, debug unlock),
  - jump to the flash bootloader (`0x10 02` handling),
  - external secure element protocol,
  - freshness value manager when implemented as BSW instead of a SWC.

## 4. Libraries

| Library | Use |
|---|---|
| Crc | CRC8/16/32/64 for NvM, E2E, FlsTst (error detection, **no security**) |
| E2E | Safety profiles P01–P22 etc. (counter + CRC; **not** authentication) |
| Bfx, Efx, Ifl, Ifx, Mfl, Mfx | Bit/math/interpolation helpers |
| Bmc | Multicore atomics |
| MSF (R24-11) | Library introduced in R24-11 |

## References

- AUTOSAR CP R25-11 SWS MCU Driver, Port, DIO, ADC, PWM, ICU, GPT, Watchdog, SPI Handler, I2C Driver (R24-11+), Crypto Driver, https://www.autosar.org/fileadmin/standards/R25-11/CP/
