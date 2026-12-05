/* The Switch port's self-update: downloads the newest release's NuWorld.nro, checks its signature and puts it where
 * the running one is. The question to the player and the progress are src/frontend/updatepanel.c's. */
#ifndef NUWORLD_PLATFORM_SWITCH_UPDATE_NX_H
#define NUWORLD_PLATFORM_SWITCH_UPDATE_NX_H

#include <stdbool.h>
#include <stdint.h>

#include <SDL3/SDL.h>

typedef enum NwNxUpState {
    NW_NXUP_IDLE,
    NW_NXUP_SIGNATURE, /* fetching the release's signature */
    NW_NXUP_DOWNLOAD,
    NW_NXUP_CHECK,     /* checking the signature */
    NW_NXUP_INSTALL,   /* replacing NuWorld.nro: past this, no cancelling */
    NW_NXUP_DONE,
    NW_NXUP_FAILED,
} NwNxUpState;

typedef struct NwNxUpStatus {
    NwNxUpState state;
    uint64_t done, total; /* bytes of the download; total 0 until the server says */
    char error[256];
} NwNxUpStatus;

/* main()'s arguments: argv[0] is the .nro the homebrew menu started. */
void nw_nxup_args(int argc, char **argv);

/* The start of every run: removes what an update left (the old file, a half download). */
void nw_nxup_recover(void);

/* True when this build has an update key and knows where its .nro is, so it can replace it. */
bool nw_nxup_can_install(void);

/* Main thread. Starts downloading the release with this tag (switch-v1.3); false when one is already running. */
bool nw_nxup_start(const char *tag);
void nw_nxup_status(NwNxUpStatus *out);
/* Stops a download that has not reached NW_NXUP_INSTALL. */
void nw_nxup_cancel(void);

/* After NW_NXUP_DONE: asks the homebrew menu to start the new NuWorld.nro when this one exits. The caller quits. */
bool nw_nxup_restart(void);

/* A thread with room for a TLS handshake (the default stack is small). */
SDL_Thread *nw_nxup_thread(SDL_ThreadFunction fn, const char *name, void *data);

#endif
