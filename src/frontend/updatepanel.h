/* The Switch port's update questions and progress, as boxes of the debug menu (main thread only): the first-start
 * question, and the download that the title menu's UPDATE starts. */
#ifndef NUWORLD_FRONTEND_UPDATEPANEL_H
#define NUWORLD_FRONTEND_UPDATEPANEL_H

#include <stdbool.h>

#include "frontend/settings.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Asks whether NuWorld may look for updates; the answer goes into settings (updates, updates_asked). Keeps the pointer
 * until it is answered. */
void nw_update_panel_ask(NwSettings *settings);

/* Downloads and installs the release with this tag (switch-v1.3), showing how it goes. */
void nw_update_panel_install(const char *tag);

/* True once the player chose "Restart now" in the box and the homebrew menu was asked to start NuWorld again. */
bool nw_update_panel_quit(void);

#ifdef __cplusplus
}
#endif

#endif
