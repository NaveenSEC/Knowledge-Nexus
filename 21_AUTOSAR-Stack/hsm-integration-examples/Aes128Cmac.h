/* Portable AES-128 (encrypt only) + AES-CMAC (RFC 4493) for the host model of the HSM.
 * Educational: table-based AES is NOT side-channel hardened. Real ECUs use the HSM. */
#ifndef AES128CMAC_H
#define AES128CMAC_H
#include <stddef.h>
#include <stdint.h>

void Aes128_EncryptBlock(const uint8_t key[16], const uint8_t in[16], uint8_t out[16]);
void Aes128_Cmac(const uint8_t key[16], const uint8_t* msg, size_t len, uint8_t mac[16]);
/* Constant-time compare of n bytes; returns 0 if equal */
int  Ct_Compare(const uint8_t* a, const uint8_t* b, size_t n);
#endif
