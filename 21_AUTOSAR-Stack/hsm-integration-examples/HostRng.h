/* OS random number generator standing in for the HSM TRNG. */
#ifndef HOSTRNG_H
#define HOSTRNG_H
#include <stddef.h>
#include <stdint.h>
int HostRng_Get(uint8_t* buf, size_t len);   /* 0 = OK */
#endif
