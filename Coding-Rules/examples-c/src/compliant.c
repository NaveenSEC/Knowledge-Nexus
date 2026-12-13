/*
 * compliant.c - each block is the COMPLIANT form of a rule broken in analysis/noncompliant.c.
 * Rule numbers: MISRA C:2012 (Amendments 1-4 / MISRA C:2023 numbering is compatible) and SEI CERT C.
 * Rule texts are paraphrased; see the official documents for the exact wording.
 */
#include "rules.h"
#include <stdio.h>
#include <string.h>
#include <limits.h>
#include <errno.h>
#include <stdlib.h>

/* ---------- types and constants ------------------------------------------------------- */
static const int32_t MODE_DEFAULT = 8;           /* MISRA 7.1: write 8, never 010 */
static const uint32_t TIMEOUT_MS = 500U;         /* MISRA 7.2: 'U' suffix on unsigned constants */

int32_t demo_types_and_constants(void)
{
    uint8_t  small = 200U;
    uint16_t wide;

    (void)printf("\n-- types and constants --\n");
    wide = (uint16_t)small + 100U;               /* MISRA 10.x: explicit cast, no surprise promotions */
    rule_check(MODE_DEFAULT == 8, "MISRA 7.1", "decimal constant instead of octal 010");
    rule_check(TIMEOUT_MS == 500U, "MISRA 7.2", "unsigned constant written with U");
    rule_check(wide == 300U, "MISRA Dir 4.6/10.x", "fixed-width types, explicit conversions");
    return 0;
}

/* ---------- control flow -------------------------------------------------------------- */
static const char *status_text(status_t s)
{
    const char *text;
    switch (s) {                                  /* MISRA 16.1-16.6: well-formed switch */
    case STATUS_OK:
        text = "ok";
        break;                                    /* MISRA 16.3: every clause ends in break */
    case STATUS_ERR_ARG:
        text = "bad argument";
        break;
    default:                                      /* MISRA 16.4: default always present */
        text = "error";
        break;
    }
    return text;                                  /* MISRA 15.5: single exit point (advisory) */
}

static bool is_five(int32_t a)
{
    return (a == 5);                              /* MISRA 13.4/14.4: comparison, not assignment; boolean result */
}

int32_t demo_control_flow(void)
{
    uint32_t i;
    uint32_t sum = 0U;

    (void)printf("\n-- control flow --\n");
    for (i = 0U; i < 4U; i++) {                   /* MISRA 15.6: braces on every body */
        sum += i;
    }
    rule_check(strcmp(status_text(STATUS_OK), "ok") == 0, "MISRA 16.3/16.4", "switch with break + default");
    rule_check(is_five(5) && !is_five(4), "MISRA 13.4/14.4", "no assignment inside a condition");
    rule_check(sum == 6U, "MISRA 15.6", "compound statement bodies");
    return 0;
}

/* ---------- integers ------------------------------------------------------------------- */
static status_t scale_checked(int32_t x, int32_t *out)
{
    status_t st = STATUS_ERR_RANGE;
    if ((x <= (INT32_MAX / 1000)) && (x >= (INT32_MIN / 1000))) {   /* CERT INT32-C: check before multiply */
        *out = x * 1000;
        st = STATUS_OK;
    }
    return st;
}

static status_t divide_checked(int32_t a, int32_t b, int32_t *out)
{
    status_t st = STATUS_ERR_ARG;
    if ((b != 0) && !((a == INT32_MIN) && (b == -1))) {             /* CERT INT33-C + INT32-C */
        *out = a / b;
        st = STATUS_OK;
    }
    return st;
}

int32_t demo_integers(void)
{
    int32_t r = 0;
    int32_t i = -1;
    uint32_t u = 1U;

    (void)printf("\n-- integers --\n");
    rule_check(scale_checked(3000000, &r) == STATUS_ERR_RANGE, "CERT INT32-C", "signed overflow detected before it happens");
    rule_check((scale_checked(42, &r) == STATUS_OK) && (r == 42000), "CERT INT32-C", "normal value accepted");
    rule_check(divide_checked(10, 0, &r) == STATUS_ERR_ARG, "CERT INT33-C", "division by zero refused");
    rule_check((i < 0) || ((uint32_t)i < u), "MISRA 10.4", "signed and unsigned not mixed in one comparison");
    return 0;
}

/* ---------- strings and memory ---------------------------------------------------------- */
static status_t copy_name(char *dst, size_t dst_size, const char *src)
{
    status_t st = STATUS_ERR_ARG;
    if ((dst != NULL) && (src != NULL) && (dst_size > 0U)) {
        size_t len = strlen(src);
        if (len < dst_size) {                     /* CERT STR31-C: room for the terminator */
            (void)memcpy(dst, src, len + 1U);
            st = STATUS_OK;
        } else {
            st = STATUS_ERR_RANGE;
        }
    }
    return st;
}

static int32_t *make_buffer(size_t n)
{
    int32_t *p = NULL;
    if ((n > 0U) && (n <= (SIZE_MAX / sizeof(int32_t)))) {          /* CERT MEM35-C: size cannot wrap */
        p = (int32_t *)calloc(n, sizeof(int32_t));
    }
    return p;                                     /* CERT EXP34-C: caller checks for NULL */
}

int32_t demo_strings_and_memory(void)
{
    char name[8];
    int32_t *buf;
    static int32_t pool[16];                      /* MISRA Dir 4.12/21.3: static memory instead of malloc */

    (void)printf("\n-- strings and memory --\n");
    rule_check(copy_name(name, sizeof name, "this name is too long") == STATUS_ERR_RANGE, "CERT STR31-C", "overlong copy refused");
    rule_check(copy_name(name, sizeof name, "ECU-1") == STATUS_OK, "CERT STR31-C", "fitting copy accepted");
    buf = make_buffer(4U);
    rule_check(buf != NULL, "CERT EXP34-C", "allocation checked before use");
    if (buf != NULL) {
        buf[0] = 1;
        free(buf);
        buf = NULL;                               /* CERT MEM30-C: no dangling pointer */
    }
    rule_check(make_buffer(SIZE_MAX) == NULL, "CERT MEM35-C", "wrapping size refused");
    pool[0] = 7;
    rule_check(pool[0] == 7, "MISRA Dir 4.12", "static pool used in safety code");
    return 0;
}

/* ---------- functions and errors --------------------------------------------------------- */
static uint32_t factorial_iter(uint32_t n)        /* MISRA 17.2: loop instead of recursion */
{
    uint32_t r = 1U;
    uint32_t k;
    for (k = 2U; k <= n; k++) {
        r *= k;
    }
    return r;
}

static status_t parse_u16(const char *text, uint16_t *out)
{
    status_t st = STATUS_ERR_ARG;
    if ((text != NULL) && (out != NULL)) {
        char *end = NULL;
        unsigned long v;
        errno = 0;
        v = strtoul(text, &end, 10);              /* CERT ERR34-C: strtoul, not atoi */
        if ((errno == 0) && (end != text) && (*end == '\0') && (v <= 65535UL)) {
            *out = (uint16_t)v;
            st = STATUS_OK;
        } else {
            st = STATUS_ERR_RANGE;
        }
    }
    return st;
}

int32_t demo_functions_and_errors(void)
{
    uint16_t v = 0U;

    (void)printf("\n-- functions and errors --\n");
    rule_check(factorial_iter(5U) == 120U, "MISRA 17.2", "no recursion: bounded stack use");
    rule_check(parse_u16("500", &v) == STATUS_OK, "CERT ERR34-C", "string converted with error checking");
    rule_check(parse_u16("70000", &v) == STATUS_ERR_RANGE, "CERT ERR34-C", "out-of-range text rejected");
    rule_check(parse_u16("12x", &v) == STATUS_ERR_RANGE, "CERT ERR34-C", "trailing garbage rejected");
    return 0;
}

/* ---------- I/O --------------------------------------------------------------------------- */
static status_t write_log(const char *path, const char *user_text)
{
    status_t st = STATUS_ERR_IO;
    FILE *f = fopen(path, "w");
    if (f != NULL) {                              /* CERT ERR33-C: check the result */
        if (fprintf(f, "%s\n", user_text) > 0) {  /* CERT FIO30-C: user text is DATA, not the format */
            st = STATUS_OK;
        }
        if (fclose(f) != 0) {                     /* CERT FIO42-C: close what you open */
            st = STATUS_ERR_IO;
        }
    }
    return st;
}

int32_t demo_io(void)
{
    (void)printf("\n-- I/O --\n");
    rule_check(write_log("coding_rules_demo.log", "%s%s%n attacker text") == STATUS_OK, "CERT FIO30-C/42-C", "format string safe, file closed");
    (void)remove("coding_rules_demo.log");
    return 0;
}
