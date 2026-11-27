/* dc_spin.h -- the gfx and load busy-waits that spin on race_load_spin_hook (fe10_track.c gfx_wait, fe10_trackframe.c tf_gfx_wait,
 * fe10_carfns2.c fe_car_snd_release, race/race_load.c, race/res_slot_release.c) as a switch point of the replay. The recorder's runner points the hook
 * at pp_spin (tools/native/recorder/zz_zz_zz_spin_hook_switch.patch), a switch point (PP_CR_SPIN): the words the other threads write while the
 * call waits (the gfx task count, the player state the release polls) are switch events of the record, and the harness's spin hook
 * (pp_spin_hook = dc_spin_hook, dc_main.c) applies them at the same point. dc-pre: dc_gfx_wait_hook_install(); */
#ifndef DC_SPIN_H
#define DC_SPIN_H
#include "pp_rt.h"
extern void (*race_load_spin_hook)(void);
static inline void dc_gfx_wait_hook_install(void) { race_load_spin_hook = pp_spin_hook; }
#endif
