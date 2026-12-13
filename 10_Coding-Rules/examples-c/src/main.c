/*
 * main.c - COMPLIANT versions of common MISRA C:2012 and SEI CERT C rules, with self-checks.
 * The non-compliant versions are in ../analysis/noncompliant.c (for the analysis tools only).
 * Build in Visual Studio (CodingRulesC) or with CMake / GCC (see ../README.md).
 */
#include "rules.h"
#include <stdio.h>

static int32_t g_failed = 0;

void rule_check(bool ok, const char *rule, const char *what)
{
    (void)printf("  [%s] %-22s %s\n", ok ? "ok  " : "FAIL", rule, what);   /* MISRA 17.7: result cast to void */
    if (!ok) {
        g_failed++;
    }
}

int main(void)
{
    (void)printf("Coding rules: compliant examples (MISRA C:2012 / CERT C)\n");
    (void)demo_types_and_constants();
    (void)demo_control_flow();
    (void)demo_integers();
    (void)demo_strings_and_memory();
    (void)demo_functions_and_errors();
    (void)demo_io();
    (void)printf("\n==== %d failed ====\n", (int)g_failed);
    return (g_failed == 0) ? 0 : 1;
}
