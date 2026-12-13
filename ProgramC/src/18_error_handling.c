/*
 * Topic 18 - Error handling in C
 * ------------------------------
 * C has no exceptions. Common patterns:
 *   1. Return codes (0 = success, negative/enum = error) + out-parameters for results
 *   2. errno + perror/strerror for library calls (fopen, strtol, ...)
 *   3. assert() for programmer mistakes (removed when NDEBUG is defined: Release builds)
 *   4. "goto cleanup": one exit path that frees everything, in reverse order
 *   5. setjmp/longjmp: non-local jump (rarely used; skips cleanup, use with great care)
 *
 *   open A --fail--> return error
 *     |ok
 *   alloc B --fail--> close A --> return error        (goto cleanup does this neatly)
 *     |ok
 *   work ...
 *   free B, close A, return OK
 */
#include "topics.h"
#include <errno.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
#include <setjmp.h>

typedef enum { OK = 0, ERR_ARG = -1, ERR_NOMEM = -2, ERR_RANGE = -3 } Status;

static const char *status_text(Status s)
{
    switch (s) {
    case OK: return "OK";
    case ERR_ARG: return "invalid argument";
    case ERR_NOMEM: return "out of memory";
    case ERR_RANGE: return "out of range";
    }
    return "unknown";
}

static Status safe_divide(int a, int b, int *out)
{
    if (!out || b == 0) return ERR_ARG;
    *out = a / b;
    return OK;
}

static Status process(size_t n, long *sum_out)
{
    Status st = OK;
    int *a = NULL, *b = NULL;
    size_t i;

    if (n == 0 || n > 1000) return ERR_RANGE;
    a = malloc(n * sizeof *a);
    if (!a) { st = ERR_NOMEM; goto cleanup; }
    b = malloc(n * sizeof *b);
    if (!b) { st = ERR_NOMEM; goto cleanup; }

    *sum_out = 0;
    for (i = 0; i < n; i++) { a[i] = (int)i; b[i] = 2 * (int)i; *sum_out += a[i] + b[i]; }

cleanup:                       /* single exit: free in reverse order, free(NULL) is safe */
    free(b);
    free(a);
    return st;
}

static jmp_buf recover_point;
static void deep_function(int level)
{
    if (level == 3) longjmp(recover_point, 42);     /* jump straight back to setjmp */
    if (level > 10) return;                         /* safety stop */
    deep_function(level + 1);
}

void topic_18_error_handling(void)
{
    int q = 0, code;
    long sum = 0;
    Status st;
    FILE *f;

    title("18 Error handling");

    sub("return codes");
    st = safe_divide(10, 0, &q);
    printf("  10/0 -> %s\n", status_text(st));
    EXPECT(st == ERR_ARG);
    EXPECT(safe_divide(10, 3, &q) == OK && q == 3);

    sub("errno from the C library");
    errno = 0;
    f = fopen("no_such_file.txt", "r");
    if (!f) printf("  fopen failed: errno=%d (%s)\n", errno, strerror(errno));
    EXPECT(f == NULL && errno != 0);
    errno = 0;
    (void)strtol("99999999999999999999999", NULL, 10);
    printf("  strtol overflow sets ERANGE: %s\n", errno == ERANGE ? "yes" : "no");
    EXPECT(errno == ERANGE);

    sub("goto cleanup pattern");
    st = process(10, &sum);
    printf("  process(10) -> %s, sum=%ld\n", status_text(st), sum);
    EXPECT(st == OK && sum == 135);
    EXPECT(process(0, &sum) == ERR_RANGE);

    sub("assert for programmer errors");
    assert(sum == 135);            /* aborts in Debug if false; compiled out in Release */
    printf("  assert passed (disabled in Release builds)\n");

    sub("setjmp / longjmp");
    code = setjmp(recover_point);
    if (code == 0) {
        deep_function(0);
    } else {
        printf("  recovered from depth 3 with code %d\n", code);
        EXPECT(code == 42);
    }
}
