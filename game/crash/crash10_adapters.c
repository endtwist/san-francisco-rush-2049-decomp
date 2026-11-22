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

/* crash_detect is native: its registry entry (pp_info, thunk) is in crash_detect.c */
extern const PPPortInfo pp_info_crash_detect;
/* crash_wreck_timer is native: its registry entry (pp_info, thunk) is in crash_wreck.c */
extern const PPPortInfo pp_info_crash_wreck_timer;

/* crash_effect_spawn is native: its registry entry (pp_info, thunk) is in crash_effect.c */
extern const PPPortInfo pp_info_crash_effect_spawn;

static const PPPortInfo *const pp_hand_crash10_registry[] = { &pp_info_crash_detect, &pp_info_crash_wreck_timer, &pp_info_crash_effect_spawn, 0 };

/* Entry point the runtime uses to find this table. */
const PPPortInfo *const *hand_crash10_register(void) { return pp_hand_crash10_registry; }
