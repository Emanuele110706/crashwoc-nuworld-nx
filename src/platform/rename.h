#ifndef NW_PLATFORM_RENAME_H
#define NW_PLATFORM_RENAME_H

#include <SDL3/SDL.h>

/* Moves from onto to, replacing to. The Switch SD card (FAT) refuses to rename onto a file that
   exists, so there the old file is removed first. */
static inline bool nw_rename_over(const char *from, const char *to)
{
    if (SDL_RenamePath(from, to)) {
        return true;
    }
#ifdef NW_SWITCH
    if (SDL_GetPathInfo(to, NULL) && SDL_RemovePath(to)) {
        return SDL_RenamePath(from, to);
    }
#endif
    return false;
}

#endif
