/*
 * topics.h - shared declarations for the C learning project.
 * Every topic lives in its own file in src/ and exposes one function: topic_NN_name().
 */
#ifndef TOPICS_H
#define TOPICS_H

/* Visual Studio marks some classic C functions (fopen, strcpy...) as "deprecated" in favour
 * of its own _s versions. We teach standard C here, so we silence that warning. */
#ifndef _CRT_SECURE_NO_WARNINGS
#define _CRT_SECURE_NO_WARNINGS
#endif

#include <stdio.h>

/* ---- tiny self-check framework ------------------------------------------------------- */
/* EXPECT(cond) prints [ok] or [FAIL] with the expression text, and counts the result. */
void expect_impl(int ok, const char *expr, const char *file, int line);
#define EXPECT(cond) expect_impl((cond) ? 1 : 0, #cond, __FILE__, __LINE__)

void title(const char *text);      /* prints a topic heading   */
void sub(const char *text);        /* prints a sub-heading     */

/* ---- one function per topic (see the matching src/NN_*.c file) ----------------------- */
void topic_01_basics(void);
void topic_02_data_types(void);
void topic_03_operators(void);
void topic_04_control_flow(void);
void topic_05_functions(void);
void topic_06_arrays(void);
void topic_07_pointers(void);
void topic_08_strings(void);
void topic_09_structs_unions_enums(void);
void topic_10_dynamic_memory(void);
void topic_11_scope_storage(void);
void topic_12_preprocessor(void);
void topic_13_file_io(void);
void topic_14_linked_list(void);
void topic_15_stack_queue(void);
void topic_16_sorting_searching(void);
void topic_17_bit_manipulation(void);
void topic_18_error_handling(void);
void topic_19_secure_coding(void);
void topic_20_embedded_c(void);
void topic_21_modern_c(void);
void topic_22_c89_c90(void);
void topic_23_c99(void);
void topic_24_c11(void);
void topic_25_c17(void);
void topic_26_c23(void);

/* Used by topic 11 to show linkage across files (defined in 11_scope_helper.c). */
extern int shared_counter;
int  helper_increment(void);

#endif /* TOPICS_H */
