/*
 * musyx_os.h -- the platform objects of the audio engine (native/nat_platform.h): the engine lock and the PI request completion queue.
 *
 * hw_lock_queue holds the one token of the engine lock: hw_lock_init creates it with the token in it, hwDisableIrq / hwIRQEnterCritical take the
 * token (blocking) and hwEnableIrq / hwIRQLeaveCritical return it. hw_dma_queue is signalled by the PI request list when it completes; hw_dma_wait
 * receives from it while hw.dma_busy is set. Include this header before rom_calls.h (the registry macros of the libultra names clash with the
 * prototypes of nat_platform.h).
 */
#ifndef MUSYX_OS_H
#define MUSYX_OS_H
#include "native/nat_platform.h"

extern OSMesgQueue hw_lock_queue;
extern OSMesgQueue hw_dma_queue;
#endif
