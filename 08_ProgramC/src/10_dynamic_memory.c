/*
 * Topic 10 - Dynamic memory
 * -------------------------
 * Concepts:
 *   - Memory regions of a running C program:
 *
 *        high addresses
 *       +------------------+
 *       |      stack       |  local variables, function calls (grows down)
 *       |        |         |
 *       |        v         |
 *       |                  |
 *       |        ^         |
 *       |        |         |
 *       |       heap       |  malloc / calloc / realloc (grows up)
 *       +------------------+
 *       |  .bss  (zeroed)  |  static/global variables without initialiser
 *       |  .data           |  static/global variables with initialiser
 *       |  .rodata         |  string literals, const data
 *       |  .text           |  machine code
 *       +------------------+
 *        low addresses
 *
 *   - malloc(n): n uninitialised bytes; calloc(count, size): zeroed; realloc: resize
 *   - Always check for NULL; free exactly once; set the pointer to NULL after free
 *   - Bugs: leak (no free), double free, use-after-free, overflow, using uninitialised memory
 *   - realloc may move the block: use a temporary so the old block isn't lost on failure
 *   - memcpy for non-overlapping copies, memmove when source and destination overlap
 */
#include "topics.h"
#include <stdlib.h>
#include <string.h>

typedef struct {
    int *items;
    size_t len, cap;
} IntVec;

static int vec_push(IntVec *v, int x)
{
    if (v->len == v->cap) {
        size_t ncap = v->cap ? v->cap * 2 : 4;
        int *tmp = realloc(v->items, ncap * sizeof *tmp);   /* keep old pointer until success */
        if (!tmp) return 0;
        v->items = tmp;
        v->cap = ncap;
        printf("    grew capacity to %zu\n", ncap);
    }
    v->items[v->len++] = x;
    return 1;
}

static void vec_free(IntVec *v)
{
    free(v->items);
    v->items = NULL;                 /* no dangling pointer */
    v->len = v->cap = 0;
}

void topic_10_dynamic_memory(void)
{
    int *a, *z, i, rows = 3, cols = 4;
    int **grid;
    IntVec v = { NULL, 0, 0 };
    char text[] = "abcdef";

    title("10 Dynamic memory");

    sub("malloc vs calloc");
    a = malloc(5 * sizeof *a);
    z = calloc(5, sizeof *z);
    if (!a || !z) { free(a); free(z); EXPECT(0); return; }
    for (i = 0; i < 5; i++) a[i] = i * i;
    printf("  a[4]=%d, calloc gives zeros: z[4]=%d\n", a[4], z[4]);
    EXPECT(a[4] == 16 && z[4] == 0);
    free(a); free(z);
    a = z = NULL;

    sub("growable vector with realloc");
    for (i = 1; i <= 10; i++) vec_push(&v, i * 10);
    printf("  len=%zu cap=%zu last=%d\n", v.len, v.cap, v.items[v.len - 1]);
    EXPECT(v.len == 10 && v.cap == 16 && v.items[9] == 100);
    vec_free(&v);
    EXPECT(v.items == NULL);

    sub("dynamic 2D array (array of row pointers)");
    grid = malloc((size_t)rows * sizeof *grid);
    if (grid) {
        for (i = 0; i < rows; i++) {
            int j;
            grid[i] = malloc((size_t)cols * sizeof **grid);
            if (!grid[i]) { cols = 0; break; }
            for (j = 0; j < cols; j++) grid[i][j] = i * cols + j;
        }
        if (cols) printf("  grid[2][3] = %d\n", grid[2][3]);
        EXPECT(cols && grid[2][3] == 11);
        for (i = 0; i < rows; i++) free(grid[i]);   /* free rows, then the row table */
        free(grid);
    }

    sub("memmove handles overlap, memcpy must not be used here");
    memmove(text + 2, text, 4);                     /* "abcdef" -> "ababcd" */
    printf("  %s\n", text);
    EXPECT(strcmp(text, "ababcd") == 0);

    sub("bugs to recognise (not executed)");
    printf("  leak: p = malloc(..); p = NULL;          -> memory lost\n");
    printf("  double free: free(p); free(p);           -> heap corruption\n");
    printf("  use after free: free(p); p->x = 1;        -> exploitable in real code\n");
    printf("  Tools: Visual Studio Diagnostic Tools, AddressSanitizer (/fsanitize=address)\n");
}
