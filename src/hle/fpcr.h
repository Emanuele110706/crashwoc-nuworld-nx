/* AArch64 (Switch) twin of the MXCSR handling: the FPCR's rounding mode (RMode, bits 23:22) and flush to zero (FZ,
 * bit 24). FZ flushes denormal inputs and results, so it stands for both of MXCSR's FTZ and DAZ. */
#ifndef NUWORLD_HLE_FPCR_H
#define NUWORLD_HLE_FPCR_H

#if defined(__aarch64__)
#include <stdint.h>

#define NW_FPCR_RMODE_MASK (UINT64_C(3) << 22)
#define NW_FPCR_RMODE_RZ (UINT64_C(3) << 22)
#define NW_FPCR_FZ (UINT64_C(1) << 24)

static inline uint64_t nw_fpcr_get(void)
{
    uint64_t v;
    __asm__ volatile("mrs %0, fpcr" : "=r"(v));
    return v;
}

static inline void nw_fpcr_set(uint64_t v)
{
    __asm__ volatile("msr fpcr, %0" : : "r"(v) : "memory");
}
#endif

#endif
