/*
 * Topic 06 - Arrays
 * -----------------
 * Concepts:
 *   - An array is N elements of the same type, stored contiguously
 *   - Indexes run 0..N-1. C does NOT check bounds: writing past the end is undefined behaviour
 *   - Element count: sizeof arr / sizeof arr[0]  (only works where the array is in scope)
 *   - "Array decay": passed to a function, an array becomes a pointer to its first element,
 *     so the function must also receive the length
 *   - Designated initialisers: int a[5] = { [2] = 7 };
 *   - 2D arrays are stored row by row (row-major)
 *
 *   int a[4] = {10,20,30,40};
 *   address:  1000  1004  1008  1012
 *            +-----+-----+-----+-----+
 *            | 10  | 20  | 30  | 40  |
 *            +-----+-----+-----+-----+
 *   index:      0     1     2     3        a[i] == *(a + i)
 */
#include "topics.h"

#define COUNT(a) (sizeof(a) / sizeof((a)[0]))

static int sum(const int *v, size_t n)       /* array parameter = pointer + length */
{
    int s = 0;
    size_t i;
    for (i = 0; i < n; i++) s += v[i];
    return s;
}

/* Writing "int v[10]" as a parameter is the same as "int *v": the size is lost. */
static size_t size_in_function(int *v) { (void)v; return sizeof v; }  /* size of a pointer */

static void mat_mul(int a[2][3], int b[3][2], int c[2][2])
{
    int i, j, k;
    for (i = 0; i < 2; i++)
        for (j = 0; j < 2; j++) {
            c[i][j] = 0;
            for (k = 0; k < 3; k++) c[i][j] += a[i][k] * b[k][j];
        }
}

void topic_06_arrays(void)
{
    int a[4] = { 10, 20, 30, 40 };
    int z[5] = { [2] = 7, [4] = 9 };          /* others are 0 */
    int m[2][3] = { { 1, 2, 3 }, { 4, 5, 6 } };
    int n[3][2] = { { 7, 8 }, { 9, 10 }, { 11, 12 } };
    int p[2][2];
    const char *days[] = { "Mon", "Tue", "Wed" };
    size_t i;

    title("06 Arrays");

    sub("layout and indexing");
    for (i = 0; i < COUNT(a); i++)
        printf("  a[%zu] = %d at %p\n", i, a[i], (void *)&a[i]);
    EXPECT(&a[1] - &a[0] == 1);
    EXPECT((char *)&a[1] - (char *)&a[0] == (long)sizeof(int));
    EXPECT(a[2] == *(a + 2));

    sub("element count and decay");
    printf("  sizeof a = %zu bytes, COUNT(a) = %zu, sizeof inside function = %zu (pointer)\n",
           sizeof a, COUNT(a), size_in_function(z));
    EXPECT(COUNT(a) == 4);
    EXPECT(sum(a, COUNT(a)) == 100);

    sub("designated initialisers");
    printf("  z = {%d,%d,%d,%d,%d}\n", z[0], z[1], z[2], z[3], z[4]);
    EXPECT(z[2] == 7 && z[3] == 0);

    sub("2D arrays are row-major");
    printf("  m[1][0] is element #%ld in memory\n", (long)(&m[1][0] - &m[0][0]));
    EXPECT(&m[1][0] - &m[0][0] == 3);
    mat_mul(m, n, p);
    printf("  (2x3)*(3x2) = [[%d %d] [%d %d]]\n", p[0][0], p[0][1], p[1][0], p[1][1]);
    EXPECT(p[0][0] == 58 && p[1][1] == 154);

    sub("array of strings (array of pointers)");
    for (i = 0; i < COUNT(days); i++) printf("  %s", days[i]);
    printf("\n");
    EXPECT(days[1][0] == 'T');
}
