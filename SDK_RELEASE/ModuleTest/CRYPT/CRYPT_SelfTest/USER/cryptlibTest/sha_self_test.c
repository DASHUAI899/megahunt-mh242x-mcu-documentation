#include <string.h>
#include "mh_sha.h"
#include "self_test.h"

static const uint8_t message[100] =
    "0123456789012345678901234567890123456789012345678901234567890123456789012345678901234567890123456789";
static const uint8_t sha1_expected[] = {
    0x29, 0xb0, 0xe7, 0x87, 0x82, 0x71, 0x64, 0x5f, 0xff, 0xb7,
    0xee, 0xc7, 0xdb, 0x4a, 0x74, 0x73, 0xa1, 0xc0, 0x0b, 0xc1
};
static const uint8_t sha224_expected[] = {
    0x2c, 0x09, 0xd5, 0x93, 0x30, 0x73, 0x6c, 0x5d, 0x53, 0x19, 0x0b, 0x36, 0x7d, 0x2d,
    0x91, 0xce, 0x54, 0xa5, 0x4a, 0xd9, 0x59, 0xa1, 0x6d, 0x40, 0x01, 0x83, 0xf0, 0x7f
};
static const uint8_t sha256_expected[] = {
    0x9c, 0xfe, 0x7f, 0xaf, 0xf7, 0x05, 0x42, 0x98, 0xca, 0x87, 0x55, 0x7e, 0x15, 0xa1, 0x02, 0x62,
    0xde, 0x8d, 0x3e, 0xee, 0x77, 0x82, 0x74, 0x17, 0xfb, 0xdf, 0xea, 0x1c, 0x41, 0xb9, 0xec, 0x23
};
static const uint8_t sha256_stream_expected[] = {
    0xfa, 0x0d, 0xaf, 0xbf, 0x43, 0xf1, 0xf5, 0x51, 0xe5, 0x36, 0x35, 0x3e, 0x9d, 0x1a, 0x94, 0x2a,
    0x8e, 0x86, 0xe4, 0x1a, 0x0b, 0x58, 0xdf, 0xea, 0xf2, 0x64, 0xef, 0x21, 0x7f, 0x6b, 0x86, 0x2a
};

static void sha_update_test(void)
{
    MHSHA1_Context sha1;
    MHSHA2_Context sha256;
    uint8_t block[64];
    uint8_t digest[32];

    check_status(MHSHA1_Starts(&sha1), MH_RET_SHA_SUCCESS, "MHSHA1_Starts");
    check_status(MHSHA1_Update(&sha1, message, sizeof(message)), MH_RET_SHA_SUCCESS, "MHSHA1_Update");
    check_status(MHSHA1_Finish(&sha1, digest), MH_RET_SHA_SUCCESS, "MHSHA1_Finish");
    r_printf(memcmp(digest, sha1_expected, sizeof(sha1_expected)) == 0, "SHA-1 streaming test\n");

    memset(block, 'a', sizeof(block));
    check_status(MHSHA256_Starts(&sha256), MH_RET_SHA_SUCCESS, "MHSHA256_Starts");
    check_status(MHSHA256_Update(&sha256, block, sizeof(block)), MH_RET_SHA_SUCCESS, "MHSHA256_Update");
    memset(block, 'b', sizeof(block));
    check_status(MHSHA256_Update(&sha256, block, sizeof(block)), MH_RET_SHA_SUCCESS, "MHSHA256_Update");
    check_status(MHSHA256_Update(&sha256, block, 0), MH_RET_SHA_SUCCESS, "MHSHA256_Update (empty)");
    check_status(MHSHA256_Finish(&sha256, digest), MH_RET_SHA_SUCCESS, "MHSHA256_Finish");
    r_printf(memcmp(digest, sha256_stream_expected, sizeof(sha256_stream_expected)) == 0,
             "SHA-256 streaming test\n");
}

void SHA_Test(void)
{
    uint8_t digest[32];

    sha_update_test();

    check_status(MHSHA_Sha(MHSHA256, message, sizeof(message), digest, sizeof(digest)),
                 MH_RET_SHA_SUCCESS, "MHSHA_Sha (SHA-256)");
    r_printf(memcmp(digest, sha256_expected, sizeof(sha256_expected)) == 0, "SHA-256 test\n");

    check_status(MHSHA_Sha(MHSHA1, message, sizeof(message), digest, sizeof(sha1_expected)),
                 MH_RET_SHA_SUCCESS, "MHSHA_Sha (SHA-1)");
    r_printf(memcmp(digest, sha1_expected, sizeof(sha1_expected)) == 0, "SHA-1 test\n");

    check_status(MHSHA_Sha(MHSHA224, message, sizeof(message), digest, sizeof(sha224_expected)),
                 MH_RET_SHA_SUCCESS, "MHSHA_Sha (SHA-224)");
    r_printf(memcmp(digest, sha224_expected, sizeof(sha224_expected)) == 0, "SHA-224 test\n");
}
