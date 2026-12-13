/*
 * main.c - runs the crypto API demos. Each category lives in its own file.
 *
 *   CryptoC.exe            run everything
 *   CryptoC.exe hash rsa   run only some categories
 *   CryptoC.exe list       show the categories
 *
 * Exit code = number of failed checks (0 = all good).
 */
#include "common.h"

typedef struct { const char *name; const char *file; int (*fn)(void); const char *what; } demo_t;

static const demo_t DEMOS[] = {
    { "rng",       "rng.c",       demo_rng,       "BCryptGenRandom" },
    { "hash",      "hash.c",      demo_hash,      "SHA-256 / SHA-384 / SHA-512" },
    { "hmac",      "hmac.c",      demo_hmac,      "HMAC-SHA256" },
    { "symmetric", "symmetric.c", demo_symmetric, "AES ECB / CBC / GCM" },
    { "cmac",      "cmac.c",      demo_cmac,      "AES-CMAC (SHE, SecOC)" },
    { "kdf",       "kdf.c",       demo_kdf,       "PBKDF2, HKDF" },
    { "rsa",       "rsa.c",       demo_rsa,       "RSA-3072 OAEP / PSS" },
    { "ecc",       "ecc.c",       demo_ecc,       "ECDSA P-256, ECDH P-256, X25519" },
};
#define NDEMOS (sizeof DEMOS / sizeof DEMOS[0])

int main(int argc, char **argv)
{
    size_t i;
    int a;

    printf("Crypto API demos in C (Windows CNG, bcrypt.h)\n");
    if (argc > 1 && strcmp(argv[1], "list") == 0) {
        for (i = 0; i < NDEMOS; i++)
            printf("  %-10s %-12s %s\n", DEMOS[i].name, DEMOS[i].file, DEMOS[i].what);
        return 0;
    }
    for (i = 0; i < NDEMOS; i++) {
        int selected = (argc == 1);
        for (a = 1; a < argc; a++)
            if (_stricmp(argv[a], DEMOS[i].name) == 0) selected = 1;
        if (selected) DEMOS[i].fn();
    }
    print_summary();
    return total_failures();
}
