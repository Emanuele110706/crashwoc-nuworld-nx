/* The Switch's network, for the updater only: sockets and the console's connection, and the certificates curl trusts. */
#ifndef NUWORLD_PLATFORM_SWITCH_NET_NX_H
#define NUWORLD_PLATFORM_SWITCH_NET_NX_H

#include <stdbool.h>
#include <stddef.h>

/* Any thread. Starts the sockets once and checks that the console is online; false sets SDL's error. */
bool nw_net_up(void);

/* The CA certificates (Mozilla's, assets/switch/cacert.pem) as PEM text; size counts the NUL after it. */
const unsigned char *nw_net_ca(size_t *size);

#endif
