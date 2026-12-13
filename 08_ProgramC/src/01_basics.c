/*
 * Topic 01 - Basics
 * ------------------
 * Concepts:
 *   - Structure of a C program: #include, main(), statements, return value
 *   - printf format specifiers: %d %u %ld %lld %zu %f %e %g %x %o %c %s %p %%
 *   - Field width and precision: %5d  %-5d  %05d  %.2f  %8.3f  %.3s
 *   - Escape sequences: \n \t \\ \" \' \0 \x41
 *   - Reading input safely: fgets + sscanf (never gets, careful with scanf)
 *
 * Compile pipeline:  .c --preprocessor--> .i --compiler--> .obj --linker--> .exe
 */
#include "topics.h"
#include <string.h>

void topic_01_basics(void)
{
    int age = 30;
    unsigned int u = 4000000000u;
    long long big = 9000000000000000000LL;
    double pi = 3.14159265358979;
    char grade = 'A';
    const char *name = "Naveen";
    size_t len = strlen(name);
    char buf[64];
    int parsed_a = 0, parsed_b = 0, n;

    title("01 Basics");

    sub("printf format specifiers");
    printf("  int %%d        : %d\n", age);
    printf("  unsigned %%u   : %u\n", u);
    printf("  long long %%lld: %lld\n", big);
    printf("  size_t %%zu    : %zu\n", len);
    printf("  double %%f     : %f   %%e: %e   %%g: %g\n", pi, pi, pi);
    printf("  hex %%x / %%X   : %x / %X   octal %%o: %o\n", 255, 255, 8);
    printf("  char %%c       : %c (code %d)\n", grade, grade);
    printf("  string %%s     : %s\n", name);
    printf("  pointer %%p    : %p\n", (void *)&age);
    printf("  percent sign  : 100%%\n");

    sub("width and precision");
    printf("  [%5d] [%-5d] [%05d]\n", 42, 42, 42);
    printf("  [%.2f] [%8.3f] [%.3s]\n", pi, pi, name);

    sub("escape sequences");
    printf("  tab:\t| quote:\" | backslash:\\ | hex \\x41 = \x41\n");

    sub("safe input pattern: fgets + sscanf (shown on a fixed string)");
    /* In a real program: fgets(buf, sizeof buf, stdin); here we use a fixed line. */
    strcpy(buf, "12 30\n");
    n = sscanf(buf, "%d %d", &parsed_a, &parsed_b);
    printf("  parsed %d values: %d and %d\n", n, parsed_a, parsed_b);

    /* snprintf writes into a buffer and never overflows it */
    n = snprintf(buf, sizeof buf, "%s is %d", name, age);
    printf("  snprintf -> \"%s\" (%d chars)\n", buf, n);

    EXPECT(n == 12);
    EXPECT(parsed_a + parsed_b == 42);
    EXPECT(len == 6);
}
