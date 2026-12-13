/* common.h - shared helpers for the C crypto demos (Windows CNG / bcrypt.h). */
#ifndef CRYPTO_COMMON_H
#define CRYPTO_COMMON_H

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <bcrypt.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#ifdef _MSC_VER
#pragma comment(lib, "bcrypt.lib")
#endif

#ifndef NT_SUCCESS
#define NT_SUCCESS(s) (((NTSTATUS)(s)) >= 0)
#endif
#ifndef STATUS_INVALID_SIGNATURE
#define STATUS_INVALID_SIGNATURE ((NTSTATUS)0xC000A000L)
#endif
#ifndef STATUS_AUTH_TAG_MISMATCH
#define STATUS_AUTH_TAG_MISMATCH ((NTSTATUS)0xC000A002L)
#endif
#ifndef STATUS_NOT_SUPPORTED
#define STATUS_NOT_SUPPORTED ((NTSTATUS)0xC00000BBL)
#endif
/* Newer SDK names, defined here in case an older SDK / MinGW header lacks them. */
#ifndef BCRYPT_ECC_CURVE_NAME
#define BCRYPT_ECC_CURVE_NAME L"ECCCurveName"
#endif
#ifndef BCRYPT_ECDH_ALGORITHM
#define BCRYPT_ECDH_ALGORITHM L"ECDH"
#endif
#ifndef BCRYPT_ECC_CURVE_25519
#define BCRYPT_ECC_CURVE_25519 L"curve25519"
#endif

/* Result of one check */
typedef enum { RES_PASS = 0, RES_FAIL = 1, RES_SKIP = 2 } result_t;

/* Print and count one check. */
void report(const char *name, result_t r, const char *detail);
/* Print a NTSTATUS error and return RES_FAIL (or RES_SKIP if the API is not supported). */
result_t nt_fail(const char *what, NTSTATUS st);
/* Print a labelled hex string. */
void print_hex(const char *label, const unsigned char *buf, size_t len);
/* Parse hex text into bytes; returns number of bytes written. */
size_t from_hex(const char *hex, unsigned char *out, size_t max);
/* 1 if equal, constant time. */
int ct_equal(const unsigned char *a, const unsigned char *b, size_t len);

void section(const char *title);
int  total_failures(void);
void print_summary(void);

/* Bail out of a demo function on CNG error. Requires a 'cleanup:' label and 'result_t res'. */
#define CHECK(call)                                   \
    do {                                              \
        NTSTATUS st_ = (call);                        \
        if (!NT_SUCCESS(st_)) {                       \
            res = nt_fail(#call, st_);                \
            goto cleanup;                             \
        }                                             \
    } while (0)

/* One demo file per API category. Each returns the number of failed checks. */
int demo_rng(void);        /* rng.c        BCryptGenRandom                        */
int demo_hash(void);       /* hash.c       SHA-256/384/512                         */
int demo_hmac(void);       /* hmac.c       HMAC-SHA256                             */
int demo_symmetric(void);  /* symmetric.c  AES ECB / CBC / GCM                     */
int demo_cmac(void);       /* cmac.c       AES-CMAC (SHE, SecOC)                   */
int demo_kdf(void);        /* kdf.c        PBKDF2, HKDF                            */
int demo_rsa(void);        /* rsa.c        RSA-OAEP, RSA-PSS                       */
int demo_ecc(void);        /* ecc.c        ECDSA P-256, ECDH P-256, X25519         */

/* Helper used by several files: one-shot hash or HMAC (key may be NULL). */
NTSTATUS hash_buffer(LPCWSTR alg, const unsigned char *key, ULONG keylen,
                     const unsigned char *data, ULONG len, unsigned char *out, ULONG outlen);

#endif
