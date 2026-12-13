/*
 * Topic 07 - Pointers
 * -------------------
 * Concepts:
 *   - A pointer holds an ADDRESS.  &x = address of x,  *p = value at address p
 *   - NULL means "points nowhere". Always check before dereferencing.
 *   - Pointer arithmetic moves in units of the pointed-to type: p + 1 skips sizeof(*p) bytes
 *   - Pointer to pointer (int **pp), used for out-parameters and 2D structures
 *   - const and pointers:
 *        const int *p   -> data is read-only, pointer can move
 *        int *const p   -> pointer is fixed, data can change
 *        const int *const p -> both fixed
 *   - void * : generic pointer (malloc, memcpy, qsort). Cast before dereferencing.
 *   - Function pointers: callbacks, tables of operations
 *
 *      x (int) @0x1000         p (int*) @0x2000         pp (int**) @0x3000
 *     +--------+              +--------+               +--------+
 *     |   42   | <----------- | 0x1000 | <------------ | 0x2000 |
 *     +--------+              +--------+               +--------+
 */
#include "topics.h"

static int add(int a, int b) { return a + b; }
static int sub_(int a, int b) { return a - b; }
static int mul(int a, int b) { return a * b; }

typedef int (*BinaryOp)(int, int);           /* name for "pointer to function (int,int)->int" */

static int apply(BinaryOp op, int a, int b) { return op(a, b); }

static void make_value(int **out, int *storage)   /* pointer-to-pointer as an out-parameter */
{
    *storage = 99;
    *out = storage;
}

void topic_07_pointers(void)
{
    int x = 42;
    int *p = &x;
    int **pp = &p;
    int arr[5] = { 1, 2, 3, 4, 5 };
    int *q = arr, *end = arr + 5;
    int total = 0;
    const int *ro = &x;      /* cannot write *ro */
    int *const fixed = &x;   /* cannot change 'fixed' itself */
    int storage, *result = NULL;
    void *generic = &x;
    BinaryOp ops[] = { add, sub_, mul };
    const char sym[] = "+-*";
    int i;

    title("07 Pointers");

    sub("address-of and dereference");
    printf("  x=%d  &x=%p  p=%p  *p=%d  **pp=%d\n", x, (void *)&x, (void *)p, *p, **pp);
    *p = 50;                                  /* writes x through the pointer */
    EXPECT(x == 50 && **pp == 50);

    sub("pointer arithmetic walks an array");
    while (q < end) total += *q++;
    printf("  sum via pointer walk = %d\n", total);
    EXPECT(total == 15);
    EXPECT(*(arr + 3) == arr[3]);

    sub("const correctness");
    *fixed = 60;                              /* allowed: data is not const */
    printf("  *ro=%d (read only view of x)\n", *ro);
    EXPECT(*ro == 60);

    sub("pointer to pointer as out-parameter");
    make_value(&result, &storage);
    EXPECT(result != NULL && *result == 99);

    sub("void pointer");
    printf("  *(int*)generic = %d\n", *(int *)generic);
    EXPECT(*(int *)generic == 60);

    sub("function pointers: a tiny calculator table");
    for (i = 0; i < 3; i++) printf("  8 %c 3 = %d\n", sym[i], apply(ops[i], 8, 3));
    EXPECT(apply(mul, 6, 7) == 42);

    sub("NULL check before use");
    p = NULL;
    if (p) printf("  never printed\n");
    else printf("  p is NULL, not dereferenced\n");
    EXPECT(p == NULL);
}
