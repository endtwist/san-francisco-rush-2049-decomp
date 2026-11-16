/* gamecore/ported/hand/crash10_adapters.c — the crash10 hand ports (docs/078) registered
 * for pp_call dispatch (hand ports are primary, docs/058 sec. 5):
 *   0x800E0B20 crash detection   (gamecore/crash/crash_detect.c; no decomp name; caller:
 *                                 the per-car physics step 0x800E3724)
 *   0x800D138C wreck timer       (gamecore/crash/crash_wreck.c; the decomp label
 *                                 "car_select_handler" is wrong; caller: the car update
 *                                 0x800E56F8, a0 = s16 car index)
 *   0x8008EA10 car effect spawner (gamecore/crash/crash_effect.c; the explosion particles of a
 *                                 wreck are its type 5; the decomp label "entity_spawn_init"
 *                                 is wrong; o32 a0..a3 as every caller passes them)
 * The addresses the task named for this lane (0x800A9390 "car_crash_detect", 0x800A99C8
 * "car_crash_response", 0x800A51E0 "car_damage_visual") are NOT crash code: zlib deflate
 * build_tree / _tr_flush_block and a heap compaction (docs/078 sec. 1); they are left to
 * their generated ports.
 * Registration: hand_crash10_register() returns this file's NULL-terminated PPPortInfo
 * table (origin 'h'), auto-discovered (docs/059 sec. 12). Sources: crash10_adapters.mk.
 * Validation: gamecore/crash/test.sh (ROM-vs-C oracle on the wreck captures + designed
 * perturbations, branch coverage, mutation). */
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

/* Auto-discovery entry point (docs/059 sec. 12). */
const PPPortInfo *const *hand_crash10_register(void) { return pp_hand_crash10_registry; }
