/* cmac.c - AES-CMAC (RFC 4493). The MAC used by SHE key update (M3/M5) and AUTOSAR SecOC. */
#include "common.h"

int demo_cmac(void)
{
    unsigned char key[16], msg[16], exp[16], tag[16];
    NTSTATUS st;

    section("CMAC: AES-128-CMAC");
    from_hex("2b7e151628aed2a6abf7158809cf4f3c", key, 16);
    from_hex("6bc1bee22e409f96e93d7e117393172a", msg, 16);
    from_hex("070a16b46b4d4144f79bdd9dd04a287c", exp, 16);

    /* AES-CMAC is opened like a hash, with the key as the "secret" (Windows 8+). */
    st = hash_buffer(BCRYPT_AES_CMAC_ALGORITHM, key, 16, msg, 16, tag, 16);
    if (st == (NTSTATUS)0xC0000225L /* STATUS_NOT_FOUND */ || st == STATUS_NOT_SUPPORTED) {
        report("AES-CMAC", RES_SKIP, "AES-CMAC provider not available");
        return 0;
    }
    if (!NT_SUCCESS(st)) { report("AES-CMAC", nt_fail("hash_buffer(AES-CMAC)", st), NULL); return 1; }
    print_hex("CMAC tag", tag, 16);
    report("AES-CMAC RFC 4493 example 2", ct_equal(tag, exp, 16) ? RES_PASS : RES_FAIL, NULL);
    print_hex("SecOC MAC(24)", tag, 3);   /* SecOC often sends only the first 24 bits */
    return !ct_equal(tag, exp, 16);
}
