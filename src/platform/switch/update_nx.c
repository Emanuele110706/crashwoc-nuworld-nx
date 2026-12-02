#include "platform/switch/update_nx.h"

#include <switch.h>

#include "platform/http.h"
#include "platform/log.h"
#include "platform/switch/net_nx.h"
#include "platform/switch/update_key.h"
#include "platform/update.h"
#include "updater/verify.h"

#define NW_NXUP_DEFAULT "sdmc:/switch/NuWorld/NuWorld.nro"
#define NW_NXUP_NEW ".new"
#define NW_NXUP_OLD ".old"
#define NW_NXUP_NRO "NuWorld.nro"
#define NW_NXUP_SIG "NuWorld.nro.sig"
#define NW_NXUP_MAX (48ull << 20) /* the .nro is 12 MB; this stops a wrong file early */
#define NW_NXUP_TIMEOUT_MS 30000
#define NW_NXUP_STACK (512 * 1024)

static int nw_nxup_argc;
static char **nw_nxup_argv;
static char nw_nxup_path[512];

static struct {
    SDL_Mutex *lock;
    SDL_AtomicInt state, cancel;
    SDL_AtomicInt done_kib, total_kib;
    char error[256];
    char tag[32];
    SDL_Thread *thread;
} nw_nxup;

void nw_nxup_args(int argc, char **argv)
{
    nw_nxup_argc = argc;
    nw_nxup_argv = argv;
}

static bool nw_nxup_ends_with(const char *s, const char *end)
{
    size_t n = SDL_strlen(s), m = SDL_strlen(end);
    return n >= m && SDL_strcasecmp(s + n - m, end) == 0;
}

/* The running .nro: what the homebrew menu (or a forwarder) says, else where the guide puts it. */
static bool nw_nxup_resolve(void)
{
    if (nw_nxup_path[0]) {
        return true;
    }
    const char *arg0 = nw_nxup_argc > 0 && nw_nxup_argv ? nw_nxup_argv[0] : NULL;
    const char *path = arg0 && nw_nxup_ends_with(arg0, ".nro") && SDL_GetPathInfo(arg0, NULL) ? arg0 : NW_NXUP_DEFAULT;
    if (!SDL_GetPathInfo(path, NULL) || SDL_strlen(path) + sizeof(NW_NXUP_NEW) >= sizeof(nw_nxup_path)) {
        return false;
    }
    SDL_strlcpy(nw_nxup_path, path, sizeof(nw_nxup_path));
    nw_log_info(NW_LOG_NET, "update: NuWorld.nro is %s", nw_nxup_path);
    return true;
}

static char *nw_nxup_beside(const char *suffix)
{
    char *path = NULL;
    return SDL_asprintf(&path, "%s%s", nw_nxup_path, suffix) >= 0 ? path : NULL;
}

bool nw_nxup_can_install(void)
{
    return nw_verify_has_key(nw_nxup_keys, NW_NXUP_KEYS) && nw_nxup_resolve();
}

void nw_nxup_recover(void)
{
    if (!nw_nxup_resolve()) {
        return;
    }
    char *fresh = nw_nxup_beside(NW_NXUP_NEW), *old = nw_nxup_beside(NW_NXUP_OLD);
    if (fresh && SDL_GetPathInfo(fresh, NULL)) {
        SDL_RemovePath(fresh); /* a download that did not finish */
    }
    /* This run started from nw_nxup_path, so it is there: the file an update moved aside has done its job. */
    if (old && SDL_GetPathInfo(old, NULL) && SDL_RemovePath(old)) {
        nw_log_info(NW_LOG_NET, "update: removed the previous NuWorld.nro");
    }
    SDL_free(fresh);
    SDL_free(old);
}

SDL_Thread *nw_nxup_thread(SDL_ThreadFunction fn, const char *name, void *data)
{
    SDL_PropertiesID props = SDL_CreateProperties();
    SDL_SetPointerProperty(props, SDL_PROP_THREAD_CREATE_ENTRY_FUNCTION_POINTER, (void *)fn);
    SDL_SetStringProperty(props, SDL_PROP_THREAD_CREATE_NAME_STRING, name);
    SDL_SetPointerProperty(props, SDL_PROP_THREAD_CREATE_USERDATA_POINTER, data);
    SDL_SetNumberProperty(props, SDL_PROP_THREAD_CREATE_STACKSIZE_NUMBER, NW_NXUP_STACK);
    SDL_Thread *thread = SDL_CreateThreadWithProperties(props);
    SDL_DestroyProperties(props);
    return thread;
}

static void nw_nxup_fail(const char *text)
{
    SDL_LockMutex(nw_nxup.lock);
    SDL_strlcpy(nw_nxup.error, text, sizeof(nw_nxup.error));
    SDL_UnlockMutex(nw_nxup.lock);
    nw_log_warn(NW_LOG_NET, "update: %s", text);
    SDL_SetAtomicInt(&nw_nxup.state, NW_NXUP_FAILED);
}

/* "<what>: <SDL's reason>" */
static void nw_nxup_fail_sdl(const char *what)
{
    char text[256];
    SDL_snprintf(text, sizeof(text), "%s: %s", what, SDL_GetError());
    nw_nxup_fail(text);
}

static bool nw_nxup_progress(void *user, uint64_t done, uint64_t total)
{
    (void)user;
    SDL_SetAtomicInt(&nw_nxup.done_kib, (int)(done >> 10));
    SDL_SetAtomicInt(&nw_nxup.total_kib, (int)(total >> 10));
    return !SDL_GetAtomicInt(&nw_nxup.cancel);
}

/* New file beside the old one, checked, then swapped in: the old one is only moved aside, never removed before the
 * new one is in place (FAT cannot rename over a file). */
static bool nw_nxup_swap(const char *fresh)
{
    char *old = nw_nxup_beside(NW_NXUP_OLD);
    bool ok = old != NULL;
    if (ok && SDL_GetPathInfo(old, NULL)) {
        ok = SDL_RemovePath(old);
    }
    ok = ok && SDL_RenamePath(nw_nxup_path, old);
    if (!ok) {
        nw_nxup_fail_sdl("cannot move NuWorld.nro aside");
    } else if (!SDL_RenamePath(fresh, nw_nxup_path)) {
        nw_nxup_fail_sdl("cannot put the new NuWorld.nro in place");
        SDL_RenamePath(old, nw_nxup_path);
        ok = false;
    }
    SDL_free(old);
    return ok;
}

static int SDLCALL nw_nxup_job(void *unused)
{
    (void)unused;
    char agent[64], url[256], *signature = NULL, *fresh = nw_nxup_beside(NW_NXUP_NEW);
    SDL_snprintf(agent, sizeof(agent), "NuWorld-NX/%s", NW_PORT_VERSION);
    int status = 0;

    SDL_SetAtomicInt(&nw_nxup.state, NW_NXUP_SIGNATURE);
    SDL_snprintf(url, sizeof(url), "https://github.com/" NW_UPDATE_REPO "/releases/download/%s/" NW_NXUP_SIG,
                 nw_nxup.tag);
    if (!fresh) {
        nw_nxup_fail("out of memory");
    } else if (!nw_net_up()) {
        nw_nxup_fail_sdl("no connection");
    } else if (!nw_http_get(url, agent, NW_NXUP_TIMEOUT_MS, &signature, &status)) {
        nw_nxup_fail_sdl("cannot get the signature");
    } else if (status != 200) {
        char text[96];
        SDL_snprintf(text, sizeof(text), "this release has no signature (the server answered %d)", status);
        nw_nxup_fail(text);
    } else {
        SDL_SetAtomicInt(&nw_nxup.state, NW_NXUP_DOWNLOAD);
        SDL_snprintf(url, sizeof(url), "https://github.com/" NW_UPDATE_REPO "/releases/download/%s/" NW_NXUP_NRO,
                     nw_nxup.tag);
        if (!nw_http_download(url, agent, NW_NXUP_TIMEOUT_MS, fresh, NW_NXUP_MAX, nw_nxup_progress, NULL)) {
            nw_nxup_fail(SDL_GetAtomicInt(&nw_nxup.cancel) ? "cancelled" : SDL_GetError());
        } else {
            SDL_SetAtomicInt(&nw_nxup.state, NW_NXUP_CHECK);
            NwVerify result = nw_verify_nro(fresh, nw_nxup.tag, signature, nw_nxup_keys, NW_NXUP_KEYS);
            if (result != NW_VERIFY_OK) {
                nw_nxup_fail(nw_verify_text(result));
            } else if (SDL_GetAtomicInt(&nw_nxup.cancel)) {
                nw_nxup_fail("cancelled");
            } else {
                SDL_SetAtomicInt(&nw_nxup.state, NW_NXUP_INSTALL);
                if (nw_nxup_swap(fresh)) {
                    nw_log_info(NW_LOG_NET, "update: %s is in place", nw_nxup.tag);
                    SDL_SetAtomicInt(&nw_nxup.state, NW_NXUP_DONE);
                }
            }
        }
        if (SDL_GetAtomicInt(&nw_nxup.state) == NW_NXUP_FAILED && fresh && SDL_GetPathInfo(fresh, NULL)) {
            SDL_RemovePath(fresh); /* never leave a file that failed its check beside the real one */
        }
    }
    SDL_free(signature);
    SDL_free(fresh);
    return 0;
}

bool nw_nxup_start(const char *tag)
{
    int state = SDL_GetAtomicInt(&nw_nxup.state);
    if (state != NW_NXUP_IDLE && state != NW_NXUP_FAILED && state != NW_NXUP_DONE) {
        return false;
    }
    if (nw_nxup.thread) {
        SDL_WaitThread(nw_nxup.thread, NULL); /* the last job has ended (its state says so) */
        nw_nxup.thread = NULL;
    }
    if (!nw_nxup.lock) {
        nw_nxup.lock = SDL_CreateMutex();
    }
    nw_nxup.error[0] = '\0';
    SDL_SetAtomicInt(&nw_nxup.cancel, 0);
    SDL_SetAtomicInt(&nw_nxup.done_kib, 0);
    SDL_SetAtomicInt(&nw_nxup.total_kib, 0);
    SDL_strlcpy(nw_nxup.tag, tag, sizeof(nw_nxup.tag));
    if (!nw_nxup.lock || !nw_nxup_can_install()) {
        nw_nxup_fail(nw_nxup.lock ? "this build cannot install updates (no key, or NuWorld.nro not found)"
                                  : "out of memory");
        return true;
    }
    SDL_SetAtomicInt(&nw_nxup.state, NW_NXUP_SIGNATURE);
    nw_nxup.thread = nw_nxup_thread(nw_nxup_job, "update-install", NULL);
    if (!nw_nxup.thread) {
        nw_nxup_fail_sdl("no thread");
    }
    return true;
}

void nw_nxup_status(NwNxUpStatus *out)
{
    out->state = (NwNxUpState)SDL_GetAtomicInt(&nw_nxup.state);
    out->done = (uint64_t)SDL_GetAtomicInt(&nw_nxup.done_kib) << 10;
    out->total = (uint64_t)SDL_GetAtomicInt(&nw_nxup.total_kib) << 10;
    out->error[0] = '\0';
    if (out->state == NW_NXUP_FAILED && nw_nxup.lock) {
        SDL_LockMutex(nw_nxup.lock);
        SDL_strlcpy(out->error, nw_nxup.error, sizeof(out->error));
        SDL_UnlockMutex(nw_nxup.lock);
    }
}

void nw_nxup_cancel(void)
{
    SDL_SetAtomicInt(&nw_nxup.cancel, 1);
}

bool nw_nxup_restart(void)
{
    char args[sizeof(nw_nxup_path) + 4];
    SDL_snprintf(args, sizeof(args), "\"%s\"", nw_nxup_path);
    Result rc = envSetNextLoad(nw_nxup_path, args);
    if (R_FAILED(rc)) {
        nw_log_warn(NW_LOG_NET, "update: the homebrew menu would not restart NuWorld (0x%x)", rc);
    }
    return R_SUCCEEDED(rc);
}
