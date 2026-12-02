/* The Switch's network, for the updater only: sockets and the console's connection. */
#ifndef NUWORLD_PLATFORM_SWITCH_NET_NX_H
#define NUWORLD_PLATFORM_SWITCH_NET_NX_H

#include <stdbool.h>

/* Any thread. Starts the sockets once and checks that the console is online; false sets SDL's error. */
bool nw_net_up(void);

#endif
