#ifndef CRYPT_SELF_TEST_H
#define CRYPT_SELF_TEST_H

#include <stdint.h>

void AES_Test(void);
void DES_Test(void);
void TDES_Test(void);
void SHA_Test(void);
void SM3_Test(void);

void check_status(uint32_t status, uint32_t expected, const char *name);
void r_printf(int passed, const char *name);
void print_hex(const char *label, const void *buffer, uint32_t length);

#endif
