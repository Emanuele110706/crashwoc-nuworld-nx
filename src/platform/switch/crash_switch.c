/* The Switch's crash handling: no signals, backtraces or dumps there, so a fatal error goes to the log and the
 * homebrew menu's error screen comes from the system. Same API as src/platform/crash.c. */
#include "platform/crash.h"

#include <stdlib.h>

#include <SDL3/SDL.h>

#include "platform/log.h"

void nw_crash_install(void)
{
}

void nw_crash_sink(intptr_t file, bool to_stderr)
{
    (void)file;
    (void)to_stderr;
}

void nw_crash_dumps(const char *dir)
{
    (void)dir;
}

void nw_crash_arm(void)
{
}

void nw_crash_on_state(size_t (*fn)(char *out, size_t size))
{
    (void)fn;
}

void nw_crash_phase(const char *what, unsigned i, unsigned n)
{
    (void)what;
    (void)i;
    (void)n;
}

void nw_crash_fatal(const char *message)
{
    nw_log_error(NW_LOG_APP, "FATAL: %s", message);
}

_Noreturn void nw_crash_test(const char *kind)
{
    nw_log_info(NW_LOG_APP, "crash test: %s", kind);
    abort();
}

const char *nw_crash_symbol(const void *addr, uintptr_t *offset)
{
    (void)addr;
    if (offset) {
        *offset = 0;
    }
    return NULL;
}
