/* The Switch updater's check of a download (src/updater/verify.c) against signatures made by tools/nxsign.py. */
#include <stdio.h>

#include <SDL3/SDL.h>

#include "monocypher-ed25519.h"
#include "updater/verify.h"

static int failures;

#define CHECK(cond) \
    do { \
        if (!(cond)) { \
            fprintf(stderr, "%s:%d: CHECK(%s) failed\n", __FILE__, __LINE__, #cond); \
            failures++; \
        } \
    } while (0)

/* Made with tools/nxsign.py: the seed 00 01 02 ... 1f, the file below, the tag below. */
static const uint8_t nw_test_pub[32] = { 0x03, 0xa1, 0x07, 0xbf, 0xf3, 0xce, 0x10, 0xbe, 0x1d, 0x70, 0xdd,
                                        0x18, 0xe7, 0x4b, 0xc0, 0x99, 0x67, 0xe4, 0xd6, 0x30, 0x9b, 0xa5,
                                        0x0d, 0x5f, 0x1d, 0xdc, 0x86, 0x64, 0x12, 0x55, 0x31, 0xb8 };
static const char nw_test_sig[] =
    "cc4e13e8525f215c419a1e200091dc6376bebcf9f5e1d3de6df93e746f44e619"
    "564534626c9b060dfa996c6a245743517d89e2e02c37cca4db75fa98a8f64e09";
#define NW_TEST_TAG "switch-v1.3"
#define NW_TEST_PATH "nw_test_nxverify.nro"

/* 0x400 bytes: a pattern, "NRO0" at 0x10 and the program's size, 0x300, at 0x18. */
static void nw_test_file(const char *path, bool nro, int flip)
{
    uint8_t data[0x400];
    for (int i = 0; i < (int)sizeof(data); i++) {
        data[i] = (uint8_t)(i * 7 + 3);
    }
    if (nro) {
        SDL_memcpy(data + 0x10, "NRO0", 4);
        SDL_memset(data + 0x18, 0, 4);
        data[0x19] = 0x03;
    }
    if (flip >= 0) {
        data[flip] ^= 1;
    }
    CHECK(SDL_SaveFile(path, data, sizeof(data)));
}

int main(void)
{
    const uint8_t keys[2][32] = { { 0 }, { 0 } };
    uint8_t good[2][32] = { { 0 }, { 0 } };
    SDL_memcpy(good[1], nw_test_pub, 32); /* a second key: any of them may have signed */

    CHECK(!nw_verify_has_key(keys, 2));
    CHECK(nw_verify_has_key(good, 2));

    nw_test_file(NW_TEST_PATH, true, -1);
    CHECK(nw_verify_nro(NW_TEST_PATH, NW_TEST_TAG, nw_test_sig, good, 2) == NW_VERIFY_OK);
    CHECK(nw_verify_nro(NW_TEST_PATH, NW_TEST_TAG, nw_test_sig, keys, 2) == NW_VERIFY_NO_KEY);

    /* the signature with white space around it, as a text file has it */
    char padded[256];
    SDL_snprintf(padded, sizeof(padded), "\n %s \r\n", nw_test_sig);
    CHECK(nw_verify_nro(NW_TEST_PATH, NW_TEST_TAG, padded, good, 2) == NW_VERIFY_OK);

    /* another tag: an old signed file cannot pass for the newest release */
    CHECK(nw_verify_nro(NW_TEST_PATH, "switch-v1.4", nw_test_sig, good, 2) == NW_VERIFY_BAD_SIGNATURE);
    CHECK(nw_verify_nro(NW_TEST_PATH, "switch-v1.2", nw_test_sig, good, 2) == NW_VERIFY_BAD_SIGNATURE);

    /* one bit changed anywhere in the file, in the header or at the end */
    nw_test_file(NW_TEST_PATH, true, 0x11);
    CHECK(nw_verify_nro(NW_TEST_PATH, NW_TEST_TAG, nw_test_sig, good, 2) == NW_VERIFY_BAD_SIGNATURE);
    nw_test_file(NW_TEST_PATH, true, 0x3ff);
    CHECK(nw_verify_nro(NW_TEST_PATH, NW_TEST_TAG, nw_test_sig, good, 2) == NW_VERIFY_BAD_SIGNATURE);

    /* a longer or shorter file */
    uint8_t longer[0x401] = { 0 };
    CHECK(SDL_SaveFile(NW_TEST_PATH, longer, sizeof(longer)));
    CHECK(nw_verify_nro(NW_TEST_PATH, NW_TEST_TAG, nw_test_sig, good, 2) == NW_VERIFY_BAD_SIGNATURE);

    /* malformed signatures */
    nw_test_file(NW_TEST_PATH, true, -1);
    CHECK(nw_verify_nro(NW_TEST_PATH, NW_TEST_TAG, "", good, 2) == NW_VERIFY_BAD_SIGNATURE);
    CHECK(nw_verify_nro(NW_TEST_PATH, NW_TEST_TAG, "cc4e13e8", good, 2) == NW_VERIFY_BAD_SIGNATURE);
    char longer_sig[256];
    SDL_snprintf(longer_sig, sizeof(longer_sig), "%s00", nw_test_sig);
    CHECK(nw_verify_nro(NW_TEST_PATH, NW_TEST_TAG, longer_sig, good, 2) == NW_VERIFY_BAD_SIGNATURE);
    char wrong[256];
    SDL_strlcpy(wrong, nw_test_sig, sizeof(wrong));
    wrong[5] = wrong[5] == '0' ? '1' : '0';
    CHECK(nw_verify_nro(NW_TEST_PATH, NW_TEST_TAG, wrong, good, 2) == NW_VERIFY_BAD_SIGNATURE);
    wrong[5] = 'g';
    CHECK(nw_verify_nro(NW_TEST_PATH, NW_TEST_TAG, wrong, good, 2) == NW_VERIFY_BAD_SIGNATURE);

    CHECK(nw_verify_nro("nw_test_missing.nro", NW_TEST_TAG, nw_test_sig, good, 2) == NW_VERIFY_UNREADABLE);

    /* properly signed, but not an NRO: only the second check can tell */
    uint8_t seed[32], secret[64], pub[32];
    for (int i = 0; i < 32; i++) {
        seed[i] = (uint8_t)i;
    }
    crypto_ed25519_key_pair(secret, pub, seed);
    CHECK(SDL_memcmp(pub, nw_test_pub, 32) == 0); /* the same key as tools/nxsign.py's: monocypher and the other agree */
    nw_test_file(NW_TEST_PATH, false, -1);
    uint8_t digest[64], sig[64];
    uint8_t *data = SDL_LoadFile(NW_TEST_PATH, NULL);
    CHECK(data != NULL);
    crypto_sha512(digest, data, 0x400);
    SDL_free(data);
    char text[256], sig_hex[129];
    CHECK(nw_verify_message(text, sizeof(text), NW_TEST_TAG, 0x400, digest));
    crypto_ed25519_sign(sig, secret, (const uint8_t *)text, SDL_strlen(text));
    for (int i = 0; i < 64; i++) {
        SDL_snprintf(sig_hex + i * 2, 3, "%02x", sig[i]);
    }
    CHECK(nw_verify_nro(NW_TEST_PATH, NW_TEST_TAG, sig_hex, good, 2) == NW_VERIFY_NOT_NRO);

    /* the signed text itself */
    CHECK(nw_verify_message(text, sizeof(text), "switch-v1.3", 1024, digest));
    CHECK(SDL_strncmp(text, "NuWorld NX update 1\nswitch-v1.3\n1024\n", 36) == 0);
    CHECK(!nw_verify_message(text, 40, "switch-v1.3", 1024, digest));

    SDL_RemovePath(NW_TEST_PATH);
    if (failures) {
        fprintf(stderr, "%d checks failed\n", failures);
        return 1;
    }
    printf("nxverify: ok\n");
    return 0;
}
