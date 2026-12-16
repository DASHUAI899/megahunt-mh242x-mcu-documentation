#include <stdio.h>
#include "self_test.h"

void check_status(uint32_t status, uint32_t expected, const char *name)
{
    if (status != expected)
    {
        printf("Fail %s (status 0x%08lX, expected 0x%08lX)\n",
               name, (unsigned long)status, (unsigned long)expected);
        while (1)
        {
        }
    }
}

void r_printf(int passed, const char *name)
{
    if (passed)
    {
        printf("Pass %s", name);
    }
    else
    {
        printf("Fail %s", name);
        while (1)
        {
        }
    }
}

void print_hex(const char *label, const void *buffer, uint32_t length)
{
    const uint8_t *bytes = buffer;
    uint32_t i;

    printf("%s", label);
    for (i = 0; i < length; ++i)
    {
        printf("%02X", (unsigned int)bytes[i]);
    }
    printf("\n");
}
