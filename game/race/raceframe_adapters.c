/* gamecore/ported/hand/raceframe_adapters.c — race-frame hand ports of the raceframe lane
 * (docs/082), registered for pp_call dispatch (hand ports are primary, docs/058 sec. 5):
 *   (0x800C0AC0 / 0x800C04CC / 0x800C00E0: one port, frontend/fe10_attract.c, registered by
 *    hand/fe10_adapters.c; the duplicate race/rf_anim.c was dropped in batch 11, docs/082 sec. 1.4)
 *   0x800DFBA0 car surface-sound layers     (race/rf_sound.c; IPA s0 = car)
 *   0x800DFB08 sound-layer level / style    (race/rf_sound.c; IPA s0 state, f12, f28)
 *   0x8008C884 per-car ground quad          (race/rf_quad.c; o32 a0 task, a1 unused)
 * IPA inputs are explicit arguments in the order of the signature.
 * Registration: hand_raceframe_register() (auto-discovered, docs/059 sec. 12); sources:
 * raceframe_adapters.mk. Validation: gamecore/race/rftest (run by gamecore/race/test.sh). */
#include "pp_rt.h"
#include "race/raceframe.h"
#include <string.h>

#define RET0 PPRet r; memset(&r, 0, sizeof r)
static PPRet hr_layers(const PPArg *a) { RET0; rf_car_surface_layers(a[0].v.i); return r; }
static PPRet hr_layer(const PPArg *a)  { RET0; rf_layer_update(a[0].v.i, a[1].v.f, a[2].v.f); return r; }
static PPRet hr_quad(const PPArg *a)   { RET0; rf_car_quad(a[0].v.i, a[1].v.i); return r; }

static const PPPortInfo hri_DFBA0 = { "rf_car_surface_layers", 0x800DFBA0u, "i",   'v', 32, hr_layers, 'h' };
static const PPPortInfo hri_DFB08 = { "rf_layer_update",       0x800DFB08u, "iff", 'v', 32, hr_layer,  'h' };
static const PPPortInfo hri_8C884 = { "rf_car_quad",           0x8008C884u, "ii",  'v', 32, hr_quad,   'h' };

static const PPPortInfo *const g_tab[] = { &hri_DFBA0, &hri_DFB08, &hri_8C884, 0 };
const PPPortInfo *const *hand_raceframe_register(void) { return g_tab; }
