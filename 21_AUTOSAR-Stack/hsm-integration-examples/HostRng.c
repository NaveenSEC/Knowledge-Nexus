#include "HostRng.h"
#if defined(_WIN32)
#include <windows.h>
#include <bcrypt.h>
int HostRng_Get(uint8_t* buf, size_t len)
{
    NTSTATUS st = BCryptGenRandom(NULL, buf, (ULONG)len, BCRYPT_USE_SYSTEM_PREFERRED_RNG);
    return (st >= 0) ? 0 : -1;
}
#else
#include <stdio.h>
int HostRng_Get(uint8_t* buf, size_t len)
{
    FILE* f = fopen("/dev/urandom", "rb");
    size_t got;
    if (f == NULL) { return -1; }
    got = fread(buf, 1u, len, f);
    (void)fclose(f);
    return (got == len) ? 0 : -1;
}
#endif
