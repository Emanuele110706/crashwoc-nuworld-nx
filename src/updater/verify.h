/* Checks a downloaded NuWorld.nro (the Switch port's updater): the signature tools/nxsign.py made for it. */
#ifndef NUWORLD_UPDATER_VERIFY_H
#define NUWORLD_UPDATER_VERIFY_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define NW_VERIFY_KEY_SIZE 32
#define NW_VERIFY_SIGNATURE_HEX 128

typedef enum NwVerify {
    NW_VERIFY_OK,
    NW_VERIFY_NO_KEY,       /* every key is all zeros: this build was made without a real one */
    NW_VERIFY_UNREADABLE,   /* the file cannot be read */
    NW_VERIFY_NOT_NRO,      /* not a Switch homebrew file */
    NW_VERIFY_BAD_SIGNATURE /* malformed, or not made by one of the keys for this file and tag */
} NwVerify;

/* True when at least one key is not all zeros. */
bool nw_verify_has_key(const uint8_t (*keys)[NW_VERIFY_KEY_SIZE], size_t count);

/* The text that is signed: "NuWorld NX update 1", the tag, the size and the SHA-512 (hex), a line each.
 * False when out is too small. tools/nxsign.py builds the same text. */
bool nw_verify_message(char *out, size_t cap, const char *tag, uint64_t size, const uint8_t sha512[64]);

/* sig_hex: the 128 hex digits of the signature, spaces and newlines around them allowed. Any one key may have signed. */
NwVerify nw_verify_nro(const char *path, const char *tag, const char *sig_hex, const uint8_t (*keys)[NW_VERIFY_KEY_SIZE],
                       size_t count);

const char *nw_verify_text(NwVerify result);

#endif
