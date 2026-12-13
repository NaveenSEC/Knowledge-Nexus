/* common.c - reporting and hex helpers */
#include "common.h"

static int g_pass, g_fail, g_skip;

void section(const char *title)
{
    printf("\n==== %s ====\n", title);
}

void report(const char *name, result_t r, const char *detail)
{
    static const char *tag[] = { "PASS", "FAIL", "SKIP" };
    printf("  [%s] %-38s %s\n", tag[r], name, detail ? detail : "");
    if (r == RES_PASS) g_pass++;
    else if (r == RES_FAIL) g_fail++;
    else g_skip++;
}

result_t nt_fail(const char *what, NTSTATUS st)
{
    if (st == STATUS_NOT_SUPPORTED) {
        printf("  (not supported on this Windows version: %s)\n", what);
        return RES_SKIP;
    }
    printf("  error 0x%08lX from %s\n", (unsigned long)st, what);
    return RES_FAIL;
}

void print_hex(const char *label, const unsigned char *buf, size_t len)
{
    size_t i;
    printf("    %-14s", label);
    for (i = 0; i < len; i++) {
        if (i == 32) { printf("..."); break; }
        printf("%02x", buf[i]);
    }
    printf(" (%u bytes)\n", (unsigned)len);
}

static int nibble(char c)
{
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

size_t from_hex(const char *hex, unsigned char *out, size_t max)
{
    size_t n = 0;
    while (hex[0] && hex[1] && n < max) {
        int hi = nibble(hex[0]), lo = nibble(hex[1]);
        if (hi < 0 || lo < 0) break;
        out[n++] = (unsigned char)((hi << 4) | lo);
        hex += 2;
    }
    return n;
}

int ct_equal(const unsigned char *a, const unsigned char *b, size_t len)
{
    unsigned char d = 0;
    size_t i;
    for (i = 0; i < len; i++) d |= (unsigned char)(a[i] ^ b[i]);
    return d == 0;
}

int total_failures(void) { return g_fail; }

void print_summary(void)
{
    printf("\n==== Summary: %d passed, %d failed, %d skipped ====\n", g_pass, g_fail, g_skip);
}

NTSTATUS hash_buffer(LPCWSTR alg, const unsigned char *key, ULONG keylen,
                     const unsigned char *data, ULONG len, unsigned char *out, ULONG outlen)
{
    BCRYPT_ALG_HANDLE h = NULL;
    BCRYPT_HASH_HANDLE hh = NULL;
    NTSTATUS st = BCryptOpenAlgorithmProvider(&h, alg, NULL, key ? BCRYPT_ALG_HANDLE_HMAC_FLAG : 0);
    if (NT_SUCCESS(st)) st = BCryptCreateHash(h, &hh, NULL, 0, (PUCHAR)key, keylen, 0);
    if (NT_SUCCESS(st)) st = BCryptHashData(hh, (PUCHAR)data, len, 0);
    if (NT_SUCCESS(st)) st = BCryptFinishHash(hh, out, outlen, 0);
    if (hh) BCryptDestroyHash(hh);
    if (h) BCryptCloseAlgorithmProvider(h, 0);
    return st;
}
