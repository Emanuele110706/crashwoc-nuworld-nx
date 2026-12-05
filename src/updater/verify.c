#include "updater/verify.h"

#include <SDL3/SDL.h>

#include "monocypher-ed25519.h"

#define NW_VERIFY_CHUNK 65536
#define NW_NRO_MAGIC_AT 0x10
#define NW_NRO_SIZE_AT 0x18
#define NW_NRO_HEADER 0x20

bool nw_verify_has_key(const uint8_t (*keys)[NW_VERIFY_KEY_SIZE], size_t count)
{
    for (size_t i = 0; i < count; i++) {
        for (size_t j = 0; j < NW_VERIFY_KEY_SIZE; j++) {
            if (keys[i][j]) {
                return true;
            }
        }
    }
    return false;
}

bool nw_verify_message(char *out, size_t cap, const char *tag, uint64_t size, const uint8_t sha512[64])
{
    char hex[129];
    for (int i = 0; i < 64; i++) {
        SDL_snprintf(hex + i * 2, 3, "%02x", sha512[i]);
    }
    int n = SDL_snprintf(out, cap, "NuWorld NX update 1\n%s\n%llu\n%s\n", tag, (unsigned long long)size, hex);
    return n > 0 && (size_t)n < cap;
}

static int nw_verify_digit(char c)
{
    if (c >= '0' && c <= '9') {
        return c - '0';
    }
    if (c >= 'a' && c <= 'f') {
        return c - 'a' + 10;
    }
    if (c >= 'A' && c <= 'F') {
        return c - 'A' + 10;
    }
    return -1;
}

/* Exactly 128 hex digits, with white space only around them. */
static bool nw_verify_signature(const char *hex, uint8_t out[64])
{
    while (*hex == ' ' || *hex == '\n' || *hex == '\r' || *hex == '\t') {
        hex++;
    }
    for (int i = 0; i < 64; i++) {
        int hi = nw_verify_digit(hex[i * 2]), lo = hi < 0 ? -1 : nw_verify_digit(hex[i * 2 + 1]);
        if (hi < 0 || lo < 0) {
            return false;
        }
        out[i] = (uint8_t)(hi << 4 | lo);
    }
    for (const char *rest = hex + NW_VERIFY_SIGNATURE_HEX; *rest; rest++) {
        if (*rest != ' ' && *rest != '\n' && *rest != '\r' && *rest != '\t') {
            return false;
        }
    }
    return true;
}

NwVerify nw_verify_nro(const char *path, const char *tag, const char *sig_hex, const uint8_t (*keys)[NW_VERIFY_KEY_SIZE],
                       size_t count)
{
    uint8_t signature[64], digest[64], header[NW_NRO_HEADER] = { 0 };
    if (!nw_verify_has_key(keys, count)) {
        return NW_VERIFY_NO_KEY;
    }
    SDL_IOStream *file = SDL_IOFromFile(path, "rb");
    if (!file) {
        return NW_VERIFY_UNREADABLE;
    }
    uint8_t *chunk = SDL_malloc(NW_VERIFY_CHUNK);
    if (!chunk) {
        SDL_CloseIO(file);
        return NW_VERIFY_UNREADABLE;
    }
    crypto_sha512_ctx ctx;
    crypto_sha512_init(&ctx);
    uint64_t size = 0;
    bool ok = true;
    for (;;) {
        size_t got = SDL_ReadIO(file, chunk, NW_VERIFY_CHUNK);
        if (got == 0) {
            ok = SDL_GetIOStatus(file) == SDL_IO_STATUS_EOF;
            break;
        }
        if (size < sizeof(header)) {
            SDL_memcpy(header + size, chunk, SDL_min(got, sizeof(header) - (size_t)size));
        }
        crypto_sha512_update(&ctx, chunk, got);
        size += got;
    }
    crypto_sha512_final(&ctx, digest);
    SDL_free(chunk);
    SDL_CloseIO(file);
    if (!ok) {
        return NW_VERIFY_UNREADABLE;
    }
    if (!nw_verify_signature(sig_hex, signature)) {
        return NW_VERIFY_BAD_SIGNATURE;
    }
    char text[256];
    if (!nw_verify_message(text, sizeof(text), tag, size, digest)) {
        return NW_VERIFY_BAD_SIGNATURE;
    }
    bool signed_by_us = false;
    for (size_t i = 0; i < count && !signed_by_us; i++) {
        signed_by_us = nw_verify_has_key(&keys[i], 1) &&
                       crypto_ed25519_check(signature, keys[i], (const uint8_t *)text, SDL_strlen(text)) == 0;
    }
    if (!signed_by_us) {
        return NW_VERIFY_BAD_SIGNATURE;
    }
    /* After the signature, as a safeguard against a release made from the wrong file: NRO0 at 0x10 and the size the
     * header gives (the program, before the icon and the name that follow it) within the file. */
    uint32_t nro_size = (uint32_t)header[NW_NRO_SIZE_AT] | (uint32_t)header[NW_NRO_SIZE_AT + 1] << 8 |
                        (uint32_t)header[NW_NRO_SIZE_AT + 2] << 16 | (uint32_t)header[NW_NRO_SIZE_AT + 3] << 24;
    if (size < sizeof(header) || SDL_memcmp(header + NW_NRO_MAGIC_AT, "NRO0", 4) != 0 || nro_size > size) {
        return NW_VERIFY_NOT_NRO;
    }
    return NW_VERIFY_OK;
}

const char *nw_verify_text(NwVerify result)
{
    switch (result) {
    case NW_VERIFY_OK:
        return "the file is genuine";
    case NW_VERIFY_NO_KEY:
        return "this build has no update key, so it cannot check a download";
    case NW_VERIFY_UNREADABLE:
        return "the downloaded file cannot be read";
    case NW_VERIFY_NOT_NRO:
        return "the downloaded file is not a Switch homebrew file";
    case NW_VERIFY_BAD_SIGNATURE:
        return "the signature of the downloaded file is wrong";
    }
    return "unknown";
}
