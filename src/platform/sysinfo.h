/* CPU cores and RAM for the log header and the help screen. On the Switch, sdl3-nx's SDL_GetNumLogicalCPUCores never
 * returns, so the console's own figures stand in (4 cores, 4 GB). */
#ifndef NUWORLD_PLATFORM_SYSINFO_H
#define NUWORLD_PLATFORM_SYSINFO_H

#include <SDL3/SDL.h>

#ifdef __SWITCH__
#define nw_sys_cores() 4
#define nw_sys_ram_mb() 4096
#else
#define nw_sys_cores() SDL_GetNumLogicalCPUCores()
#define nw_sys_ram_mb() SDL_GetSystemRAM()
#endif

#endif
