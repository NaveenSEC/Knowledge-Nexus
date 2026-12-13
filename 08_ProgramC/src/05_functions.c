/*
 * Topic 05 - Functions
 * --------------------
 * Concepts:
 *   - Declaration (prototype) vs definition
 *   - C always passes arguments BY VALUE. To change the caller's variable, pass its address.
 *   - Return values, returning structs
 *   - Recursion and the call stack (each call gets its own stack frame)
 *   - static local variables keep their value between calls
 *   - Variadic functions with <stdarg.h> (like printf)
 *   - inline functions
 *
 *   Call stack for fact(3):
 *     | fact(1) |  <- top
 *     | fact(2) |
 *     | fact(3) |
 *     | main    |
 */
#include "topics.h"
#include <stdarg.h>

static void swap_wrong(int a, int b) { int t = a; a = b; b = t; (void)a; (void)b; }
static void swap(int *a, int *b)     { int t = *a; *a = *b; *b = t; }

static unsigned long long factorial(unsigned n) { return n <= 1 ? 1ULL : n * factorial(n - 1); }

static long long fib_memo(int n)
{
    static long long memo[93];          /* zero-initialised once, kept between calls */
    if (n <= 1) return n;
    if (memo[n]) return memo[n];
    return memo[n] = fib_memo(n - 1) + fib_memo(n - 2);
}

static int next_id(void)
{
    static int id = 100;                /* initialised only once */
    return id++;
}

static int sum_ints(int count, ...)
{
    va_list ap;
    int total = 0, i;
    va_start(ap, count);
    for (i = 0; i < count; i++) total += va_arg(ap, int);
    va_end(ap);
    return total;
}

typedef struct { int min, max; } MinMax;
static MinMax min_max(const int *v, int n)       /* returning a small struct by value */
{
    MinMax r = { v[0], v[0] };
    int i;
    for (i = 1; i < n; i++) {
        if (v[i] < r.min) r.min = v[i];
        if (v[i] > r.max) r.max = v[i];
    }
    return r;
}

static inline int square(int x) { return x * x; }

void topic_05_functions(void)
{
    int x = 1, y = 2;
    int data[] = { 5, -3, 9, 0, 4 };
    MinMax mm;
    int a, b;

    title("05 Functions");

    sub("pass by value vs pass by pointer");
    swap_wrong(x, y);
    printf("  after swap_wrong: x=%d y=%d (unchanged)\n", x, y);
    swap(&x, &y);
    printf("  after swap(&x,&y): x=%d y=%d\n", x, y);
    EXPECT(x == 2 && y == 1);

    sub("recursion");
    printf("  20! = %llu, fib(50) = %lld\n", factorial(20), fib_memo(50));
    EXPECT(factorial(5) == 120 && fib_memo(50) == 12586269025LL);

    sub("static local variable");
    a = next_id(); b = next_id();
    printf("  ids: %d, %d\n", a, b);
    EXPECT(b == a + 1);

    sub("variadic function");
    printf("  sum_ints(4, 1,2,3,4) = %d\n", sum_ints(4, 1, 2, 3, 4));
    EXPECT(sum_ints(3, 10, 20, 30) == 60);

    sub("return a struct");
    mm = min_max(data, 5);
    printf("  min=%d max=%d\n", mm.min, mm.max);
    EXPECT(mm.min == -3 && mm.max == 9);

    EXPECT(square(12) == 144);
}
