/*
 * main.c - menu that runs the C topics.
 *
 *   ProgramC.exe           interactive menu
 *   ProgramC.exe all       run every topic (exit code = number of failed checks)
 *   ProgramC.exe 7 9       run topics 7 and 9
 *   ProgramC.exe list      list topics
 */
#include "topics.h"
#include <stdlib.h>
#include <string.h>

typedef struct {
    int number;
    const char *name;
    void (*run)(void);
} Topic;

static const Topic TOPICS[] = {
    { 1, "Basics: printf, format specifiers, escape sequences", topic_01_basics },
    { 2, "Data types, sizes, limits, conversions",               topic_02_data_types },
    { 3, "Operators and precedence",                             topic_03_operators },
    { 4, "Control flow: if, switch, loops",                      topic_04_control_flow },
    { 5, "Functions, recursion, variadic functions",             topic_05_functions },
    { 6, "Arrays (1D, 2D) and array decay",                      topic_06_arrays },
    { 7, "Pointers and function pointers",                       topic_07_pointers },
    { 8, "Strings and <string.h>",                               topic_08_strings },
    { 9, "Structs, unions, enums, bit-fields",                   topic_09_structs_unions_enums },
    {10, "Dynamic memory: malloc, realloc, free",                topic_10_dynamic_memory },
    {11, "Scope, storage classes, linkage",                      topic_11_scope_storage },
    {12, "Preprocessor and macros",                              topic_12_preprocessor },
    {13, "File I/O (text and binary)",                           topic_13_file_io },
    {14, "Linked list",                                          topic_14_linked_list },
    {15, "Stack and queue (ring buffer)",                        topic_15_stack_queue },
    {16, "Sorting and searching, qsort/bsearch",                 topic_16_sorting_searching },
    {17, "Bit manipulation and endianness",                      topic_17_bit_manipulation },
    {18, "Error handling: errno, assert, setjmp",                topic_18_error_handling },
    {19, "Secure coding: unsafe vs safe patterns",               topic_19_secure_coding },
    {20, "Embedded C: registers, state machine, CRC",            topic_20_embedded_c },
    {21, "Modern C (C11/C17): _Generic, static asserts...",      topic_21_modern_c },
    {22, "Standard C89 / C90",                                   topic_22_c89_c90 },
    {23, "Standard C99",                                         topic_23_c99 },
    {24, "Standard C11",                                         topic_24_c11 },
    {25, "Standard C17 / C18 (and feature detection)",           topic_25_c17 },
    {26, "Standard C23",                                         topic_26_c23 },
};
#define TOPIC_COUNT ((int)(sizeof TOPICS / sizeof TOPICS[0]))

static int g_checks, g_failed;

void expect_impl(int ok, const char *expr, const char *file, int line)
{
    g_checks++;
    if (ok) {
        printf("    [ok]   %s\n", expr);
    } else {
        g_failed++;
        printf("    [FAIL] %s   (%s:%d)\n", expr, file, line);
    }
}

void title(const char *text) { printf("\n================ %s ================\n", text); }
void sub(const char *text)   { printf("\n--- %s ---\n", text); }

static void list_topics(void)
{
    int i;
    for (i = 0; i < TOPIC_COUNT; i++)
        printf("  %2d. %s\n", TOPICS[i].number, TOPICS[i].name);
}

static void run_topic(int n)
{
    if (n >= 1 && n <= TOPIC_COUNT) TOPICS[n - 1].run();
    else printf("No topic %d\n", n);
}

static void run_all(void)
{
    int i;
    for (i = 0; i < TOPIC_COUNT; i++) TOPICS[i].run();
}

static void summary(void)
{
    printf("\n==== %d checks, %d failed ====\n", g_checks, g_failed);
}

int main(int argc, char **argv)
{
    char line[32];
    int i;

    printf("Learn C by example - %d topics\n", TOPIC_COUNT);

    if (argc > 1) {                                   /* command-line mode */
        for (i = 1; i < argc; i++) {
            if (strcmp(argv[i], "all") == 0) run_all();
            else if (strcmp(argv[i], "list") == 0) list_topics();
            else run_topic(atoi(argv[i]));
        }
        summary();
        return g_failed;
    }

    for (;;) {                                         /* interactive menu */
        printf("\n");
        list_topics();
        printf("\nTopic number, 'a' for all, 'q' to quit: ");
        if (!fgets(line, sizeof line, stdin) || line[0] == 'q') break;
        if (line[0] == 'a') run_all();
        else run_topic(atoi(line));
        summary();
    }
    return g_failed;
}
