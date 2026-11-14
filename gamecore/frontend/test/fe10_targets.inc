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
#include "fe10_w_trackdraw.inc"
#include "fe10_w_cardraw.inc"
#include "fe10_w_plydraw.inc"
#include "fe10_w_menudraw.inc"
#include "fe10_w_mainui.inc"
#include "fe10_w_video.inc"
#include "fe10_w_attract.inc"
/* lane b13a playthrough (docs/095) */
#include "fe10_w_ptres.inc"
#include "fe10_w_ptrec.inc"
#include "fe10_w_ptpg.inc"
#include "fe10_w_ptcir.inc"
#include "fe10_w_ptpak.inc"
/* batch 14 post-race ports (docs/105) */
#include "fe10_w_ptend.inc"
#include "fe10_w_ptrum.inc"
#include "fe10_w_ptcird.inc"
/* batch 15 lane U (docs/110) */
#include "fe10_w_ptu.inc"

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
#include "fe10_t_trackdraw.inc"
#include "fe10_t_cardraw.inc"
#include "fe10_t_plydraw.inc"
#include "fe10_t_menudraw.inc"
#include "fe10_t_mainui.inc"
#include "fe10_t_video.inc"
#include "fe10_t_attract.inc"
#include "fe10_t_ptres.inc"
#include "fe10_t_ptrec.inc"
#include "fe10_t_ptpg.inc"
#include "fe10_t_ptcir.inc"
#include "fe10_t_ptpak.inc"
/* batch 14 post-race ports (docs/105) */
#include "fe10_t_ptend.inc"
#include "fe10_t_ptrum.inc"
#include "fe10_t_ptcird.inc"
/* batch 15 lane U (docs/110) */
#include "fe10_t_ptu.inc"
};
