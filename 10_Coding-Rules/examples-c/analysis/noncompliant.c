/*
 * noncompliant.c - DELIBERATELY BAD code for rule-checking tools. It is never compiled into the program.
 * Each function breaks one MISRA C:2012 / CERT C rule (number in the comment).
 *
 *   cppcheck --addon=misra --enable=style analysis/noncompliant.c
 *   clang-tidy analysis/noncompliant.c -checks='-*,cert-*,bugprone-*' -- -std=c11
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

int g_mode = 010;                                  /* MISRA 7.1: octal constant (is it 10 or 8?) */

int scale(int x)                                   /* MISRA 8.4: no prior declaration (external linkage) */
{
    return x * 1000;                               /* CERT INT32-C: may overflow */
}

void copy_name(char *dst, const char *src)
{
    strcpy(dst, src);                              /* CERT STR31-C: no size check */
}

int status_to_text(int s)
{
    switch (s) {                                   /* MISRA 16.4: no default label */
    case 0:
        puts("ok");                                /* MISRA 16.3: missing break (fall-through) */
    case 1:
        puts("warn");
        break;
    }
    return 0;
}

void log_user(const char *user_text)
{
    printf(user_text);                             /* CERT FIO30-C: user text as a format string */
}

int *make_buffer(size_t n)
{
    int *p = malloc(n * sizeof(int));              /* MISRA 21.3 / Dir 4.12: dynamic memory; CERT MEM35-C: n*size may wrap */
    p[0] = 1;                                      /* CERT EXP34-C: malloc result not checked for NULL */
    return p;
}

void use_after_free(void)
{
    char *s = malloc(8);
    if (s == NULL) { return; }
    free(s);
    s[0] = 'x';                                    /* CERT MEM30-C: use after free */
}

int check(int a)
{
    if (a = 5) {                                   /* MISRA 13.4 / 14.4: assignment used as a condition */
        return 1;
    }
    return 0;
}

int factorial(int n)
{
    return (n <= 1) ? 1 : n * factorial(n - 1);    /* MISRA 17.2: recursion */
}

void ignore_result(void)
{
    strlen("x");                                   /* MISRA 17.7: return value ignored */
    fopen("log.txt", "w");                         /* CERT FIO42-C/ERR33-C: file never checked or closed */
}

int compare_unsigned(void)
{
    int i = -1;
    unsigned int u = 1u;
    return i < u;                                  /* MISRA 10.4: mixed signed/unsigned (true or false?) */
}

int random_key(void)
{
    return rand();                                 /* CERT MSC30-C: rand() is not for security */
}

void unreachable_code(int x)
{
    return;
    x++;                                           /* MISRA 2.1: unreachable code */
}
