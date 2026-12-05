#include "platform/switch/net_nx.h"

#include <SDL3/SDL.h>

#include <switch.h>

#include "platform/log.h"

static Mutex nw_net_lock;
static bool nw_net_started, nw_net_nifm;

bool nw_net_up(void)
{
    mutexLock(&nw_net_lock);
    if (!nw_net_started) {
        /* Without nifm the sockets may still work: it only tells us early that there is no connection. */
        Result rc = nifmInitialize(NifmServiceType_User);
        nw_net_nifm = R_SUCCEEDED(rc);
        if (!nw_net_nifm) {
            nw_log_warn(NW_LOG_NET, "net: nifm did not start (0x%x)", rc);
        }
        rc = socketInitializeDefault();
        if (R_FAILED(rc)) {
            mutexUnlock(&nw_net_lock);
            return SDL_SetError("the network did not start (0x%x)", rc);
        }
        nw_net_started = true;
    }
    mutexUnlock(&nw_net_lock);
    if (nw_net_nifm) {
        NifmInternetConnectionType type;
        u32 strength;
        NifmInternetConnectionStatus status = 0;
        Result rc = nifmGetInternetConnectionStatus(&type, &strength, &status);
        /* nifm fails outright (rather than answering "not connected") when there is no network at all. */
        if (R_FAILED(rc) || status != NifmInternetConnectionStatus_Connected) {
            return SDL_SetError("the console is not connected to the internet");
        }
    }
    return true;
}
