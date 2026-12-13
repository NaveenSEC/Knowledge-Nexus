/*
 * Topic 03 - Operators and precedence
 * -----------------------------------
 * Concepts:
 *   - Arithmetic + - * / %   (integer division truncates toward zero since C99)
 *   - Increment: ++i (change, then use) vs i++ (use, then change)
 *   - Relational < <= > >= == !=   and logical && || ! (short-circuit!)
 *   - Bitwise & | ^ ~ << >>
 *   - Assignment and compound assignment: = += -= *= /= %= &= |= ^= <<= >>=
 *   - Conditional ?: , comma operator, sizeof
 *   - Precedence trap: (flags & MASK == MASK) means flags & (MASK == MASK)
 */
#include "topics.h"

static int calls;
static int touch(int v) { calls++; return v; }

void topic_03_operators(void)
{
    int a = 7, b = 2, i = 5, pre, post;
    unsigned flags = 0x06, mask = 0x04, expected = 0x04;
    int x;

    title("03 Operators");

    sub("arithmetic");
    printf("  7/2=%d  7%%2=%d  -7/2=%d  -7%%2=%d\n", a / b, a % b, -a / b, -a % b);
    EXPECT(-7 / 2 == -3 && -7 % 2 == -1);

    sub("pre and post increment");
    pre = ++i;      /* i becomes 6, pre = 6 */
    post = i++;     /* post = 6, then i becomes 7 */
    printf("  pre=%d post=%d i=%d\n", pre, post, i);
    EXPECT(pre == 6 && post == 6 && i == 7);

    sub("short-circuit evaluation");
    calls = 0;
    x = touch(0) && touch(1);     /* right side never runs */
    printf("  0 && f(): result %d, calls %d\n", x, calls);
    EXPECT(calls == 1);

    sub("bitwise");
    printf("  6&3=%d 6|3=%d 6^3=%d ~0u=%#x 1<<4=%d 32>>2=%d\n", 6 & 3, 6 | 3, 6 ^ 3, ~0u, 1 << 4, 32 >> 2);
    EXPECT((6 & 3) == 2 && (6 | 3) == 7 && (6 ^ 3) == 5);

    sub("precedence trap: == binds tighter than &");
    printf("  flags & mask == expected  -> %u (parsed as flags & (mask == expected))\n", flags & (mask == expected));
    printf("  (flags & mask) == expected -> %d (what you meant)\n", (flags & mask) == expected);
    EXPECT(((flags & mask) == mask) == 1);

    sub("ternary, comma, compound assignment");
    x = (a > b) ? a : b;
    printf("  max(7,2) = %d\n", x);
    x = (a++, a + 10);            /* comma: evaluate left, result is right */
    printf("  (a++, a+10) = %d\n", x);
    x = 10; x += 5; x <<= 1; x %= 7;
    printf("  10 += 5, <<= 1, %%= 7 -> %d\n", x);
    EXPECT(x == 2);
}
