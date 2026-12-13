/*
 * Topic 04 - Control flow
 * -----------------------
 * Concepts:
 *   - if / else if / else
 *   - switch: integer cases, break, fall-through, default
 *   - Loops: for, while, do-while (runs at least once)
 *   - break (leave the loop) and continue (skip to next iteration)
 *   - goto: only for "jump to cleanup" in C (see topic 18)
 *
 *        +-------+   true   +------+
 *   ---> | cond? |--------->| body |---+
 *        +-------+          +------+   |
 *            ^ false: exit             |
 *            +-------------------------+
 */
#include "topics.h"
#include <string.h>

static const char *grade(int score)
{
    if (score >= 90) return "A";
    else if (score >= 75) return "B";
    else if (score >= 50) return "C";
    else return "F";
}

static int days_in_month(int month, int leap)
{
    switch (month) {
    case 2:
        return leap ? 29 : 28;
    case 4: case 6: case 9: case 11:   /* fall-through groups several labels */
        return 30;
    default:
        return 31;
    }
}

void topic_04_control_flow(void)
{
    int i, sum = 0, count = 0, n = 0;
    char fizz[200] = "";

    title("04 Control flow");

    sub("if / else if");
    printf("  95->%s 80->%s 60->%s 10->%s\n", grade(95), grade(80), grade(60), grade(10));
    EXPECT(strcmp(grade(80), "B") == 0);

    sub("switch with grouped cases");
    printf("  Feb(leap)=%d Apr=%d Dec=%d\n", days_in_month(2, 1), days_in_month(4, 0), days_in_month(12, 0));
    EXPECT(days_in_month(2, 1) == 29 && days_in_month(11, 0) == 30);

    sub("for loop with continue: sum of odd numbers 1..9");
    for (i = 1; i <= 10; i++) {
        if (i % 2 == 0) continue;
        sum += i;
    }
    printf("  sum = %d\n", sum);
    EXPECT(sum == 25);

    sub("while loop with break: first power of 2 above 1000");
    i = 1;
    while (1) {
        i *= 2;
        if (i > 1000) break;
    }
    printf("  %d\n", i);
    EXPECT(i == 1024);

    sub("do-while runs at least once");
    do { count++; } while (count < 0);
    EXPECT(count == 1);

    sub("FizzBuzz 1..15");
    for (i = 1; i <= 15; i++) {
        char item[16];
        if (i % 15 == 0) strcpy(item, "FizzBuzz");
        else if (i % 3 == 0) strcpy(item, "Fizz");
        else if (i % 5 == 0) strcpy(item, "Buzz");
        else snprintf(item, sizeof item, "%d", i);
        strcat(fizz, item);
        strcat(fizz, i < 15 ? " " : "");
    }
    printf("  %s\n", fizz);
    EXPECT(strstr(fizz, "14 FizzBuzz") != NULL);

    sub("nested loops: multiplication table 1..4");
    for (i = 1; i <= 4; i++) {
        int j;
        printf("  ");
        for (j = 1; j <= 4; j++) { printf("%4d", i * j); n++; }
        printf("\n");
    }
    EXPECT(n == 16);
}
