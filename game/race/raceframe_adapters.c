/*
 * raceframe_adapters — registers the race-frame sound and ground-quad ports.
 *
 * PPArg adapters for rf_car_surface_layers, rf_layer_update and rf_car_quad,
 * registered for dispatch by hand_raceframe_register(). IPA inputs are explicit
 * arguments, in the order of the signature.
 *
 * ROM: 0x800DFBA0 (1192 bytes)  rf_car_surface_layers
 * ROM: 0x800DFB08 (152 bytes)  rf_layer_update
 * ROM: 0x8008C884 (2048 bytes)  rf_car_quad
 */
#include "pp_rt.h"
#include "native/nat.h"
#include "race/raceframe.h"
#include "render/car_native.h"
#include <string.h>

#define RET0 PPRet r; memset(&r, 0, sizeof r)
/* the layer record at an N64 address: layers[slot] is 60 bytes of three 20-byte records (handle, level, style, two more words) */
static PPRet hr_layer(const PPArg *a)
{
    RET0;
    u32 off = a[0].v.i - nat_map_n64(layers);

    rf_layer_update(&layers[off / sizeof(layers_t)], (s32)(off % sizeof(layers_t) / 20u), a[1].v.f, a[2].v.f);
    return r;
}
static PPRet hr_quad(const PPArg *a)   { RET0; rf_car_quad(car_slot_at(a[0].v.i), (s32)a[1].v.i); return r; }

/* rf_car_surface_layers is native: its registry entry (pp_info, thunk) is in rf_sound.c */
extern const PPPortInfo pp_info_rf_car_surface_layers;
static const PPPortInfo hri_layer_update = { "rf_layer_update",       0x800DFB08u, "iff", 'v', 32, hr_layer,  'h' };
static const PPPortInfo hri_car_quad = { "rf_car_quad",           0x8008C884u, "ii",  'v', 32, hr_quad,   'h' };

static const PPPortInfo *const g_tab[] = { &pp_info_rf_car_surface_layers, &hri_layer_update, &hri_car_quad, 0 };
const PPPortInfo *const *hand_raceframe_register(void) { return g_tab; }
