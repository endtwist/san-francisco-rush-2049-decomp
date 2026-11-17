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
