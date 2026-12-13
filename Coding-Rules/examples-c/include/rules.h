/* rules.h - compliant examples for the coding-rules course (MISRA C:2012 / CERT C style). */
#ifndef RULES_H
#define RULES_H

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

/* MISRA Dir 4.6: use fixed-width types that show size and signedness */
typedef enum { STATUS_OK = 0, STATUS_ERR_ARG, STATUS_ERR_RANGE, STATUS_ERR_IO } status_t;

/* One check per rule group; each returns the number of failed checks */
int32_t demo_types_and_constants(void);
int32_t demo_control_flow(void);
int32_t demo_integers(void);
int32_t demo_strings_and_memory(void);
int32_t demo_functions_and_errors(void);
int32_t demo_io(void);

/* tiny reporter (main.c) */
void rule_check(bool ok, const char *rule, const char *what);

#endif /* RULES_H */
