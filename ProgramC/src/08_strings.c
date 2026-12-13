/*
 * Topic 08 - Strings
 * ------------------
 * Concepts:
 *   - A C string is a char array ending with '\0' (the terminator). "Hi" uses 3 bytes.
 *   - String literal ("abc") is read-only; char s[] = "abc" is a modifiable copy.
 *   - <string.h>: strlen, strcpy/strncpy, strcat, strcmp, strchr, strstr, strtok, memcpy
 *   - strncpy does NOT always add '\0'; prefer snprintf for safe copying/formatting
 *   - Conversions: strtol / strtod with error checking (atoi has no error reporting)
 *   - <ctype.h>: isdigit, isalpha, toupper ...
 *
 *     char s[6] = "Hello";
 *     +---+---+---+---+---+----+
 *     | H | e | l | l | o | \0 |
 *     +---+---+---+---+---+----+
 */
#include "topics.h"
#include <string.h>
#include <ctype.h>
#include <stdlib.h>
#include <errno.h>

extern char g_long_text[];
char g_long_text[] = "truncate me";      /* global, so it could change at run time */

static size_t my_strlen(const char *s)
{
    const char *p = s;
    while (*p) p++;
    return (size_t)(p - s);
}

static void reverse(char *s)
{
    size_t i, j = strlen(s);
    for (i = 0; j > 0 && i < --j; i++) {
        char t = s[i]; s[i] = s[j]; s[j] = t;
    }
}

static int parse_int(const char *text, long *out)
{
    char *end;
    errno = 0;
    *out = strtol(text, &end, 10);
    return errno == 0 && end != text && *end == '\0';   /* whole string must be a number */
}

void topic_08_strings(void)
{
    char s[] = "Hello";
    char buf[32];
    char csv[] = "speed,rpm,temp";
    char *tok;
    int count = 0;
    long v;
    char up[16];
    size_t i;

    title("08 Strings");

    sub("terminator and length");
    printf("  sizeof s = %zu, strlen = %zu, my_strlen = %zu\n", sizeof s, strlen(s), my_strlen(s));
    EXPECT(sizeof s == 6 && strlen(s) == 5 && s[5] == '\0');

    sub("safe copy and concatenate with snprintf");
    snprintf(buf, sizeof buf, "%s, %s!", s, "World");
    printf("  %s\n", buf);
    EXPECT(strcmp(buf, "Hello, World!") == 0);
    if (snprintf(buf, 6, "%s", g_long_text) >= 6)   /* never overflows, always terminated */
        printf("  truncated: \"%s\" (return value tells you it did not fit)\n", buf);
    EXPECT(strlen(buf) == 5);

    sub("compare and search");
    printf("  strcmp(\"abc\",\"abd\") < 0: %d\n", strcmp("abc", "abd") < 0);
    printf("  strchr -> \"%s\", strstr -> \"%s\"\n", strchr("key=value", '='), strstr("can_bus_frame", "bus"));
    EXPECT(strstr("can_bus_frame", "bus") != NULL);

    sub("tokenise with strtok (modifies the string)");
    for (tok = strtok(csv, ","); tok; tok = strtok(NULL, ",")) { printf("  [%s]", tok); count++; }
    printf("\n");
    EXPECT(count == 3);

    sub("reverse in place, upper-case with ctype");
    strcpy(buf, "stressed");
    reverse(buf);
    for (i = 0; buf[i] && i < sizeof up - 1; i++) up[i] = (char)toupper((unsigned char)buf[i]);
    up[i] = '\0';
    printf("  %s -> %s\n", buf, up);
    EXPECT(strcmp(buf, "desserts") == 0);

    sub("string to number with error checking");
    printf("  \"123\" ok=%d   \"12x\" ok=%d   \"\" ok=%d\n",
           parse_int("123", &v), parse_int("12x", &v), parse_int("", &v));
    EXPECT(parse_int("-42", &v) && v == -42);
    EXPECT(!parse_int("12x", &v));
}
