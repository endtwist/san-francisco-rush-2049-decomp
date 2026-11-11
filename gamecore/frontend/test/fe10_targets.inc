/* lane fe10 oracle targets (docs/076). One wrapper file + one table file per
 * source file (fe10_w_<file>.inc / fe10_t_<file>.inc), so each port's targets
 * live next to each other without touching the others. */
#define R(nm, call) static u32 run_##nm(const u32 *a) { (void)a; call; }
#include "fe10_w_track.inc"
#include "fe10_w_car.inc"
#include "fe10_w_carsetup.inc"
#include "fe10_w_tracksetup.inc"
#include "fe10_w_trackframe.inc"
#include "fe10_w_carfns1.inc"
#include "fe10_w_carfns2.inc"
#include "fe10_w_cheats.inc"

/* name, ROM address, ROM size (bytes), wrapper, IPA maps, return compare (1 v0), argregs */
static Target T[] = {
#include "fe10_t_track.inc"
#include "fe10_t_car.inc"
#include "fe10_t_carsetup.inc"
#include "fe10_t_tracksetup.inc"
#include "fe10_t_trackframe.inc"
#include "fe10_t_carfns1.inc"
#include "fe10_t_carfns2.inc"
#include "fe10_t_cheats.inc"
};
