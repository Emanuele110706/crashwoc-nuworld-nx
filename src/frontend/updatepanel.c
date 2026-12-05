#include "frontend/updatepanel.h"

#include <SDL3/SDL.h>

#include "frontend/debug.h"
#include "platform/log.h"
#include "platform/switch/update_nx.h"

#define NW_UPDATE_BAR 24

static NwSettings *nw_updpanel_settings;
static char nw_updpanel_tag[32];
static bool nw_updpanel_quit;

static bool nw_updpanel_ask(void *user)
{
    (void)user;
    bool open = true;
    nw_debug_text("NuWorld can look for a new version of this Switch port each time it starts.");
    nw_debug_text("It asks github.com (UluP-Labs/crashwoc-nuworld-nx) which release is the newest. GitHub sees your "
                  "IP address, as any website does; nothing else about you or your console is sent.");
    nw_debug_text("If there is a newer one, the title menu says so. Nothing is downloaded until you choose it, and "
                  "what is downloaded is checked against a signature before it replaces NuWorld.nro.");
    nw_debug_text("If you say no, the console never goes online. You can change this later: L3 + R3, then "
                  "Settings > Check for updates.");
    bool yes = nw_debug_button("Yes, check for updates");
    nw_debug_same_line(0.0f);
    bool no = nw_debug_button("No, stay offline");
    if ((yes || no) && nw_updpanel_settings) {
        nw_updpanel_settings->updates = yes;
        nw_updpanel_settings->updates_asked = true;
        nw_log_info(NW_LOG_APP, "update: the player said %s", yes ? "yes" : "no");
        open = false;
    }
    return open;
}

void nw_update_panel_ask(NwSettings *settings)
{
    nw_updpanel_settings = settings;
    nw_debug_prompt("Check for updates?", nw_updpanel_ask, NULL);
}

/* "switch-v1.3" -> "1.3" */
static const char *nw_updpanel_version(void)
{
    return SDL_strncmp(nw_updpanel_tag, "switch-v", 8) == 0 ? nw_updpanel_tag + 8 : nw_updpanel_tag;
}

static void nw_updpanel_bar(uint64_t done, uint64_t total)
{
    char bar[NW_UPDATE_BAR + 1];
    int filled = total ? (int)SDL_min(done * NW_UPDATE_BAR / total, (uint64_t)NW_UPDATE_BAR) : 0;
    for (int i = 0; i < NW_UPDATE_BAR; i++) {
        bar[i] = i < filled ? '#' : '-';
    }
    bar[NW_UPDATE_BAR] = '\0';
    if (total) {
        nw_debug_text("[%s] %d%%", bar, (int)(done * 100 / total));
        nw_debug_text("%.1f of %.1f MB", (double)done / 1048576.0, (double)total / 1048576.0);
    } else {
        nw_debug_text("[%s]", bar);
    }
}

static bool nw_updpanel_install(void *user)
{
    (void)user;
    NwNxUpStatus st;
    bool open = true;
    nw_nxup_status(&st);
    switch (st.state) {
    case NW_NXUP_IDLE:
    case NW_NXUP_SIGNATURE:
        nw_debug_text("Updating to NuWorld Switch Port %s...", nw_updpanel_version());
        nw_debug_text("Getting the release's signature.");
        break;
    case NW_NXUP_DOWNLOAD:
        nw_debug_text("Updating to NuWorld Switch Port %s...", nw_updpanel_version());
        nw_updpanel_bar(st.done, st.total);
        break;
    case NW_NXUP_CHECK:
        nw_debug_text("Updating to NuWorld Switch Port %s...", nw_updpanel_version());
        nw_debug_text("Checking the download's signature.");
        break;
    case NW_NXUP_INSTALL:
        nw_debug_text("Replacing NuWorld.nro. Do not turn the console off.");
        break;
    case NW_NXUP_DONE:
        nw_debug_text("NuWorld Switch Port %s is installed.", nw_updpanel_version());
        nw_debug_text("Restart NuWorld to play it. Your saves and settings are kept. Until then, this session keeps "
                      "running the version you started.");
        if (nw_debug_button("Restart now")) {
            nw_nxup_restart();
            nw_updpanel_quit = true;
            open = false;
        }
        nw_debug_same_line(0.0f);
        if (nw_debug_button("Later")) {
            open = false;
        }
        return open;
    case NW_NXUP_FAILED:
        nw_debug_text("The update did not work.");
        nw_debug_warning(st.error);
        if (SDL_strstr(st.error, "certificate") || SDL_strstr(st.error, "SSL") || SDL_strstr(st.error, "TLS")) {
            nw_debug_text("A wrong date makes the connection look unsafe: check the console's date and time in System "
                          "Settings.");
        }
        nw_debug_text("NuWorld.nro was not touched. You can also download the release yourself from the GitHub "
                      "page.");
        if (nw_debug_button("Try again")) {
            nw_nxup_start(nw_updpanel_tag);
        }
        nw_debug_same_line(0.0f);
        if (nw_debug_button("Close")) {
            open = false;
        }
        return open;
    }
    if (st.state != NW_NXUP_INSTALL && nw_debug_button("Cancel")) {
        nw_nxup_cancel();
    }
    return open;
}

void nw_update_panel_install(const char *tag)
{
    SDL_strlcpy(nw_updpanel_tag, tag, sizeof(nw_updpanel_tag));
    nw_nxup_start(tag);
    nw_debug_prompt("Update NuWorld", nw_updpanel_install, NULL);
}

bool nw_update_panel_quit(void)
{
    bool quit = nw_updpanel_quit;
    nw_updpanel_quit = false;
    return quit;
}
