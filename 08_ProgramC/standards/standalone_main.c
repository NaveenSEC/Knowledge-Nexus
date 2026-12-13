/* standalone_main.c - run ONE topic on its own, so it can be compiled with a specific -std flag.
 * Strict C89 on purpose, so it works with every standard.
 *   gcc -std=c99 -pedantic -Iinclude -DSTANDALONE_TOPIC=topic_23_c99 standards/standalone_main.c src/23_c99.c
 */
#include "topics.h"

#ifndef STANDALONE_TOPIC
#error "define STANDALONE_TOPIC, e.g. -DSTANDALONE_TOPIC=topic_23_c99"
#endif

static int g_checks, g_failed;

void expect_impl(int ok, const char *expr, const char *file, int line)
{
    g_checks++;
    if (ok) printf("    [ok]   %s\n", expr);
    else { g_failed++; printf("    [FAIL] %s   (%s:%d)\n", expr, file, line); }
}
void title(const char *text) { printf("\n================ %s ================\n", text); }
void sub(const char *text) { printf("\n--- %s ---\n", text); }
int shared_counter = 0;
int helper_increment(void) { return ++shared_counter; }

int main(void)
{
    STANDALONE_TOPIC();
    printf("\n==== %d checks, %d failed ====\n", g_checks, g_failed);
    return g_failed;
}
