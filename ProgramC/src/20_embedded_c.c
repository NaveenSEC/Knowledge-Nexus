/*
 * Topic 20 - Embedded C patterns
 * ------------------------------
 * Concepts:
 *   - Fixed-width types (uint8_t, uint32_t) so sizes match the hardware
 *   - Memory-mapped registers: volatile pointers to fixed addresses
 *        #define GPIOA_ODR (*(volatile uint32_t *)0x48000014u)   (real MCU)
 *     Here we "map" a fake register block in RAM so the demo runs on a PC.
 *   - volatile: the compiler must not cache or remove accesses (hardware may change the value)
 *   - Finite state machines: switch on state, table-driven transitions
 *   - Lookup tables in const (stored in flash/ROM on an MCU)
 *   - Fixed-point math (Q15) when there's no FPU
 *   - CRC for data integrity (CRC-32 of "123456789" must be 0xCBF43926)
 *   - No malloc after start-up, no recursion: deterministic memory (MISRA C)
 *
 *   Traffic light FSM:
 *     +-----+  timer  +--------+  timer  +--------+
 *     | RED |-------->| GREEN  |-------->| YELLOW |
 *     +-----+         +--------+         +--------+
 *        ^                                    |
 *        +---------------- timer -------------+
 *     any state --fault--> BLINK (safe state)
 */
#include "topics.h"
#include <stdint.h>
#include <string.h>

/* ---- fake peripheral ---------------------------------------------------- */
typedef struct {
    volatile uint32_t MODER;     /* mode register    */
    volatile uint32_t IDR;       /* input data       */
    volatile uint32_t ODR;       /* output data      */
} GPIO_TypeDef;

static GPIO_TypeDef fake_gpioa;                 /* on an MCU: #define GPIOA ((GPIO_TypeDef *)0x48000000u) */
#define GPIOA (&fake_gpioa)
#define LED_PIN 5u

static void gpio_init_output(GPIO_TypeDef *port, unsigned pin)
{
    port->MODER &= ~(3u << (pin * 2));           /* clear 2-bit mode field */
    port->MODER |=  (1u << (pin * 2));           /* 01 = general purpose output */
}
static void led_toggle(void) { GPIOA->ODR ^= (1u << LED_PIN); }

/* ---- state machine ---------------------------------------------------------- */
typedef enum { ST_RED, ST_GREEN, ST_YELLOW, ST_BLINK } LightState;
typedef enum { EV_TIMER, EV_FAULT } Event;

static LightState next_state(LightState s, Event e)
{
    if (e == EV_FAULT) return ST_BLINK;
    switch (s) {
    case ST_RED:    return ST_GREEN;
    case ST_GREEN:  return ST_YELLOW;
    case ST_YELLOW: return ST_RED;
    case ST_BLINK:  return ST_BLINK;             /* stays safe until reset */
    }
    return ST_BLINK;
}

/* ---- CRC-32 (IEEE 802.3, reflected, poly 0xEDB88320) ----------------------- */
static uint32_t crc32(const uint8_t *data, size_t len)
{
    uint32_t crc = 0xFFFFFFFFu;
    size_t i;
    int b;
    for (i = 0; i < len; i++) {
        crc ^= data[i];
        for (b = 0; b < 8; b++) crc = (crc >> 1) ^ (0xEDB88320u & (0u - (crc & 1u)));
    }
    return ~crc;
}

/* ---- CRC-8 SAE J1850 (used in AUTOSAR E2E profiles) ------------------------- */
static uint8_t crc8_j1850(const uint8_t *data, size_t len)
{
    uint8_t crc = 0xFF;
    size_t i;
    int b;
    for (i = 0; i < len; i++) {
        crc ^= data[i];
        for (b = 0; b < 8; b++) crc = (crc & 0x80u) ? (uint8_t)((crc << 1) ^ 0x1Du) : (uint8_t)(crc << 1);
    }
    return (uint8_t)(crc ^ 0xFFu);
}

/* ---- Q15 fixed point: value = int16 / 32768 --------------------------------- */
typedef int16_t q15_t;
static q15_t q15_mul(q15_t a, q15_t b) { return (q15_t)(((int32_t)a * b) >> 15); }

/* ---- const lookup table (lives in flash on an MCU) --------------------------- */
static const uint8_t SEVEN_SEG[10] = { 0x3F, 0x06, 0x5B, 0x4F, 0x66, 0x6D, 0x7D, 0x07, 0x7F, 0x6F };

void topic_20_embedded_c(void)
{
    LightState s = ST_RED;
    const char *names[] = { "RED", "GREEN", "YELLOW", "BLINK" };
    const uint8_t check[] = "123456789";
    q15_t half = 16384, quarter;
    int i;

    title("20 Embedded C");

    sub("register access through a volatile struct");
    memset(&fake_gpioa, 0, sizeof fake_gpioa);
    gpio_init_output(GPIOA, LED_PIN);
    led_toggle();
    printf("  MODER=0x%08X ODR=0x%08X (LED on)\n", (unsigned)GPIOA->MODER, (unsigned)GPIOA->ODR);
    EXPECT(GPIOA->MODER == (1u << 10) && GPIOA->ODR == (1u << 5));
    led_toggle();
    EXPECT(GPIOA->ODR == 0);

    sub("state machine");
    printf("  ");
    for (i = 0; i < 4; i++) { printf("%s -> ", names[s]); s = next_state(s, EV_TIMER); }
    s = next_state(s, EV_FAULT);
    printf("%s (after fault)\n", names[s]);
    EXPECT(s == ST_BLINK);

    sub("CRC check values");
    printf("  CRC-32(\"123456789\") = 0x%08X, CRC-8 J1850 = 0x%02X\n",
           (unsigned)crc32(check, 9), (unsigned)crc8_j1850(check, 9));
    EXPECT(crc32(check, 9) == 0xCBF43926u);
    EXPECT(crc8_j1850(check, 9) == 0x4Bu);

    sub("Q15 fixed point");
    quarter = q15_mul(half, half);
    printf("  0.5 * 0.5 = %d/32768 = %.3f\n", quarter, quarter / 32768.0);
    EXPECT(quarter == 8192);

    sub("const lookup table");
    printf("  digit 7 -> segments 0x%02X\n", SEVEN_SEG[7]);
    EXPECT(SEVEN_SEG[8] == 0x7F);
}
