/*
 * crash10_adapters — dispatch entries for the crash chain.
 *
 * Registers crash_detect (0x800E0B20), crash_wreck_timer (0x800D138C) and
 * crash_effect_spawn (0x8008EA10) with the port registry, with the argument
 * adapters from pp_call's o32 registers to the C signatures. The ROM's own names for
 * these three are unknown or wrong, so the C names are descriptive. hand_crash10_register
 * returns the table; the runtime's hand-port discovery finds it.
 *
 * ROM: none (C helper)
 */
#include "pp_rt.h"
#include "crash/crash.h"
#include <string.h>

static PPRet hc_crash_detect(const PPArg *a) { PPRet r; memset(&r, 0, sizeof r); crash_detect(a[0].v.i); return r; }
static PPRet hc_crash_wreck_timer(const PPArg *a) { PPRet r; memset(&r, 0, sizeof r); crash_wreck_timer((s32)a[0].v.i); return r; }

static PPRet hc_crash_effect_spawn(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    crash_effect_spawn((s32)a[0].v.i, a[1].v.i, (s32)a[2].v.i, a[3].v.i);
    return r;
}

static const PPPortInfo hci_E0B20 = { "crash_detect",      0x800E0B20u, "i", 'v', 32, hc_crash_detect,      'h' };
static const PPPortInfo hci_D138C = { "crash_wreck_timer", 0x800D138Cu, "i", 'v', 32, hc_crash_wreck_timer, 'h' };

static const PPPortInfo hci_8EA10 = { "crash_effect_spawn", 0x8008EA10u, "iiii", 'v', 32, hc_crash_effect_spawn, 'h' };

static const PPPortInfo *const pp_hand_crash10_registry[] = { &hci_E0B20, &hci_D138C, &hci_8EA10, 0 };

/* Entry point the runtime uses to find this table. */
const PPPortInfo *const *hand_crash10_register(void) { return pp_hand_crash10_registry; }
