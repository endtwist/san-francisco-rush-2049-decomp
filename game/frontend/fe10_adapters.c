/* gamecore/ported/hand/fe10_adapters.c — dispatch entries of lane fe10
 * (SELECT TRACK and car select, docs/076). Registered by the auto-discovery of
 * gamecore/ported/Makefile (hand_fe10_register(): main-image ports, valid in
 * any build).
 *
 * The front-end overlay (image A) ports share the overlay address range with the
 * battle HUD image B (docs/072 sec. 3). They carry origin 'A': boot_overlay_install()
 * installs them for image A only (image B resident -> the battle port / loud stub).
 * None of their addresses is a registry or image-B entry, so a build without the
 * boot layer that dispatches them by address only reaches them from image-A code.
 */
#include "pp_rt.h"
#include <string.h>
#include <stdlib.h>

void fe_track_screen(void);
void fe_track_leave(void);
void fe_car_screen(void);
void fe_car_setup(void);

#define RET0 PPRet r; memset(&r, 0, sizeof r)
static PPRet t_track(const PPArg *a) { RET0; (void)a; fe_track_screen(); return r; }
static PPRet t_track_leave(const PPArg *a) { RET0; (void)a; fe_track_leave(); return r; }

static PPRet t_car(const PPArg *a) { RET0; (void)a; fe_car_screen(); return r; }
static PPRet t_car_setup(const PPArg *a) { RET0; (void)a; fe_car_setup(); return r; }
static const PPPortInfo fe10_803A1EAC = { "fe_car_screen", 0x803A1EACu, "", 'v', 32, t_car, 'A' };
static const PPPortInfo fe10_803A0FD8 = { "fe_car_setup", 0x803A0FD8u, "", 'v', 32, t_car_setup, 'A' };
static const PPPortInfo fe10_8038E5DC = { "fe_track_screen", 0x8038E5DCu, "", 'v', 32, t_track, 'A' };
static const PPPortInfo fe10_8038B940 = { "fe_track_leave", 0x8038B940u, "", 'v', 32, t_track_leave, 'A' };

static const PPPortInfo *const g_core[] = { &fe10_8038E5DC, &fe10_8038B940, &fe10_803A1EAC, &fe10_803A0FD8, NULL };
/* per-group lists of the further SELECT TRACK / car-select statics (gamecore/frontend/fe10_<group>.c) */
extern const PPPortInfo *const fe10_tracksetup_entries[], *const fe10_trackframe_entries[],
    *const fe10_carfns1_entries[], *const fe10_carfns2_entries[], *const fe10_cheats_entries[];
/* lane fedraw (docs/076 sec. 11): the UI draw callbacks and the remaining menu functions */
extern const PPPortInfo *const fe10_trackdraw_entries[], *const fe10_cardraw_entries[], *const fe10_plydraw_entries[],
    *const fe10_menudraw_entries[], *const fe10_mainui_entries[], *const fe10_video_entries[], *const fe10_attract_entries[];
const PPPortInfo *const *hand_fe10_register(void)
{
    static const PPPortInfo *tab[256];
    if (!tab[0]) {
        const PPPortInfo *const *lists[] = { g_core, fe10_tracksetup_entries, fe10_trackframe_entries,
                                             fe10_carfns1_entries, fe10_carfns2_entries, fe10_cheats_entries,
                                             fe10_trackdraw_entries, fe10_cardraw_entries, fe10_plydraw_entries,
                                             fe10_menudraw_entries, fe10_mainui_entries, fe10_video_entries, fe10_attract_entries };
        static const char *const names[] = { "core", "tracksetup", "trackframe", "carfns1", "carfns2", "cheats",
                                             "trackdraw", "cardraw", "plydraw", "menudraw", "mainui", "video", "attract" };
        /* development only: FE10_SKIP=group[,group] leaves a group's addresses unregistered (with
         * tools/playable/run --discover they then run as ROM code: bisecting a run difference) */
        const char *skip = getenv("FE10_SKIP");
        int n = 0;
        for (unsigned k = 0; k < sizeof lists / sizeof lists[0]; k++)
            if (!skip || !strstr(skip, names[k]))
            for (int i = 0; lists[k][i] && n < 255; i++) tab[n++] = lists[k][i];
        tab[n] = NULL;
    }
    return tab;
}
