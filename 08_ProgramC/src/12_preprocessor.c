/*
 * Topic 12 - The preprocessor
 * ---------------------------
 * The preprocessor runs BEFORE the compiler and works on text:
 *
 *   source.c --[#include, #define, #if]--> pure C text --[compiler]--> object file
 *
 * Concepts:
 *   - #include <system.h> vs "my.h"; include guards (#ifndef X / #define X / #endif) or #pragma once
 *   - Object-like macros (#define N 10) and function-like macros (#define SQ(x) ((x)*(x)))
 *   - Always parenthesise macro parameters and the whole body
 *   - Arguments with side effects are evaluated twice: SQ(i++) is a bug
 *   - Multi-statement macros: wrap in do { ... } while (0)
 *   - # turns a parameter into a string; ## pastes tokens together
 *   - Predefined: __FILE__ __LINE__ __func__ __DATE__ __STDC_VERSION__ _MSC_VER __GNUC__
 *   - Conditional compilation: #if / #ifdef / #elif / #else / #endif
 *   - X-macros: one list generates an enum AND its string table
 */
#include "topics.h"
#include <string.h>

#define SQUARE_BAD(x)  x * x
#define SQUARE(x)      ((x) * (x))
#define MAX(a, b)      ((a) > (b) ? (a) : (b))
#define STR(x)         #x
#define XSTR(x)        STR(x)
#define CONCAT(a, b)   a##b
#define VERSION_MAJOR  2
#define LOG(msg)       do { printf("  [%s:%d] %s\n", __func__, __LINE__, msg); } while (0)

/* X-macro: the list is written once */
#define CAN_STATES(X) \
    X(CAN_IDLE)       \
    X(CAN_ACTIVE)     \
    X(CAN_BUS_OFF)

#define AS_ENUM(name)   name,
#define AS_STRING(name) #name,
typedef enum { CAN_STATES(AS_ENUM) CAN_STATE_COUNT } CanState;
static const char *const CAN_STATE_NAMES[] = { CAN_STATES(AS_STRING) };

void topic_12_preprocessor(void)
{
    int i = 3;
    int CONCAT(my, Var) = 7;          /* becomes: int myVar = 7; */

    title("12 Preprocessor");

    sub("why parentheses matter");
    printf("  SQUARE_BAD(1+2) = %d (expands to 1+2*1+2)\n", SQUARE_BAD(1 + 2));
    printf("  SQUARE(1+2)     = %d\n", SQUARE(1 + 2));
    EXPECT(SQUARE(1 + 2) == 9);
    EXPECT(SQUARE_BAD(1 + 2) == 5);

    sub("side effects run twice inside macros");
    printf("  MAX(i, 2) with i=3 -> %d; prefer an inline function for safety\n", MAX(i, 2));

    sub("stringise and token paste");
    printf("  STR(hello) = \"%s\", XSTR(VERSION_MAJOR) = \"%s\", myVar = %d\n",
           STR(hello), XSTR(VERSION_MAJOR), myVar);
    EXPECT(strcmp(XSTR(VERSION_MAJOR), "2") == 0);

    sub("predefined macros");
    LOG("logged with function name and line");
    printf("  file %s, compiled %s\n", __FILE__, __DATE__);
#if defined(__STDC_VERSION__)
    printf("  __STDC_VERSION__ = %ldL\n", (long)__STDC_VERSION__);
#endif

    sub("conditional compilation: which compiler am I?");
#if defined(_MSC_VER)
    printf("  Microsoft Visual C++ %d\n", _MSC_VER);
#elif defined(__clang__)
    printf("  Clang %d.%d\n", __clang_major__, __clang_minor__);
#elif defined(__GNUC__)
    printf("  GCC %d.%d\n", __GNUC__, __GNUC_MINOR__);
#else
    printf("  unknown compiler\n");
#endif
#ifdef NDEBUG
    printf("  Release build (NDEBUG defined: assert() is disabled)\n");
#else
    printf("  Debug build\n");
#endif

    sub("X-macro: enum and names from one list");
    for (i = 0; i < CAN_STATE_COUNT; i++) printf("  %d = %s\n", i, CAN_STATE_NAMES[i]);
    EXPECT(strcmp(CAN_STATE_NAMES[CAN_BUS_OFF], "CAN_BUS_OFF") == 0);
}
