/*
 * Topic 17 - Bit manipulation and endianness
 * ------------------------------------------
 * Concepts (everyday embedded work):
 *   set bit n     : x |=  (1u << n)
 *   clear bit n   : x &= ~(1u << n)
 *   toggle bit n  : x ^=  (1u << n)
 *   test bit n    : (x >> n) & 1u
 *   read a field  : (x >> pos) & mask          write: x = (x & ~(mask << pos)) | (v << pos)
 *   use UNSIGNED types for bit work; shifting into the sign bit of an int is undefined
 *
 *   Endianness of 0x12345678 in memory:
 *     little-endian (x86, ARM default): 78 56 34 12
 *     big-endian    (network order, CAN signals in Motorola format): 12 34 56 78
 *
 *   Register layout example (32-bit control register):
 *     31        16 15     8 7   4 3 2 1 0
 *    +------------+--------+-----+-+-+-+-+
 *    |  reserved  | PRESC  |MODE |I|E|R|EN|
 *    +------------+--------+-----+-+-+-+-+
 */
#include "topics.h"
#include <stdint.h>
#include <string.h>

#define BIT(n)                 (1u << (n))
#define SET_BIT(x, n)          ((x) |= BIT(n))
#define CLEAR_BIT(x, n)        ((x) &= ~BIT(n))
#define TOGGLE_BIT(x, n)       ((x) ^= BIT(n))
#define TEST_BIT(x, n)         (((x) >> (n)) & 1u)
#define FIELD_GET(x, pos, m)   (((x) >> (pos)) & (m))
#define FIELD_SET(x, pos, m, v) ((x) = ((x) & ~((m) << (pos))) | (((v) & (m)) << (pos)))

static unsigned popcount(uint32_t x) { unsigned c = 0; while (x) { x &= x - 1; c++; } return c; }
static int is_power_of_two(uint32_t x) { return x && !(x & (x - 1)); }
static uint32_t bswap32(uint32_t x)
{
    return (x >> 24) | ((x >> 8) & 0x0000FF00u) | ((x << 8) & 0x00FF0000u) | (x << 24);
}

void topic_17_bit_manipulation(void)
{
    uint32_t reg = 0;
    uint32_t value = 0x12345678u;
    unsigned char bytes[4];
    uint16_t be_signal;
    unsigned char frame[2] = { 0x0F, 0xA0 };        /* big-endian 16-bit signal in a CAN frame */

    title("17 Bit manipulation");

    sub("set / clear / toggle / test");
    SET_BIT(reg, 0);                  /* EN  */
    SET_BIT(reg, 3);                  /* IE  */
    TOGGLE_BIT(reg, 1);
    CLEAR_BIT(reg, 1);
    printf("  reg = 0x%08X, EN=%u, bit1=%u\n", (unsigned)reg, (unsigned)TEST_BIT(reg, 0), (unsigned)TEST_BIT(reg, 1));
    EXPECT(reg == 0x9u);

    sub("fields: MODE (bits 4..7) and PRESC (bits 8..15)");
    FIELD_SET(reg, 4, 0xFu, 5u);
    FIELD_SET(reg, 8, 0xFFu, 0x3Cu);
    printf("  reg = 0x%08X, MODE=%u, PRESC=0x%X\n", (unsigned)reg,
           (unsigned)FIELD_GET(reg, 4, 0xFu), (unsigned)FIELD_GET(reg, 8, 0xFFu));
    EXPECT(reg == 0x3C59u);

    sub("counting and power-of-two tests");
    printf("  popcount(0xF0F0)=%u, 64 power of 2: %d, 96: %d\n", popcount(0xF0F0u), is_power_of_two(64), is_power_of_two(96));
    EXPECT(popcount(0xF0F0u) == 8 && is_power_of_two(64) && !is_power_of_two(96));

    sub("endianness of this machine");
    memcpy(bytes, &value, 4);
    printf("  0x12345678 in memory: %02X %02X %02X %02X -> %s-endian\n", bytes[0], bytes[1], bytes[2], bytes[3],
           bytes[0] == 0x78 ? "little" : "big");
    printf("  bswap32 -> 0x%08X\n", (unsigned)bswap32(value));
    EXPECT(bswap32(value) == 0x78563412u);

    sub("decode a big-endian signal from bytes (portable on any CPU)");
    be_signal = (uint16_t)((frame[0] << 8) | frame[1]);
    printf("  bytes 0F A0 -> %u (e.g. 4000 rpm)\n", (unsigned)be_signal);
    EXPECT(be_signal == 4000);
}
