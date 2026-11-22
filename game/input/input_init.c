/*
 * input_init — first-call initialisation of the controller path, then the first poll.
 *
 * On the first call (0x80111954 is 0) it sets the player state and mode of all players to 1, sets the stick calibration
 * ranges (0x80149AF8, 8 bytes) to 70, and creates the input mutex (queue 0x801497A8). It waits while the osContInit bit
 * pattern byte (0x80111950) is 0x80 (a byte compare), then runs controller_poll. The file carries static copies of
 * controller_poll and pad_stick_scale.
 *
 * ROM: 0x800E7038 (252 bytes)
 *
 * Native: the player state / mode flags are or_enable[] and stick_dpad[], the stick ranges pad_calib[] (two bytes a pad; the byte
 * at 0x80149AF9 is the first pad's Y range, written only when the mutex is made); the input mutex is a queue object (platform
 * state outside the model: its OS calls keep their ROM addresses). The file's copies of controller_poll and pad_stick_scale are
 * the converted function pp_controller_poll (controller_poll.c), called directly. The wait for the controller scan is the
 * original's polling loop, one pp_spin() per pass.
 */
#include "pp_rt.h"
#include "native/nat_idx.h"
#include "native/types.h"
#include "native/nat.h"
#include "rom_calls.h"
void pp_player_mode_set(s32 player, s32 value);
void pp_player_state_set(s32 player, s32 value);

#undef input_init   /* rom_calls.h names every ROM function as a call macro; this file defines it */

void pp_controller_poll(void);
void pp_input_init(void);

/* pp_player_state_set(-1, v) and pp_player_mode_set(-1, v) of the original's private copies: every player's flag */
static void players_state_set(s32 value)
{
    s32 i;

    for (i = 0; i < 4; i++)
        or_enable[i].enabled = (s8)value;
}

static void players_mode_set(s32 value)
{
    s32 i;

    for (i = 0; i < 4; i++)
        stick_dpad[i].enabled = (s8)value;
}

/* input_init @ 0x800E7038 */
void pp_input_init(void)
{
    s32 pad;

    if (init_done == 0) {
        players_state_set(1);
        players_mode_set(1);
    }
    init_done = 1;
    for (pad = 3; pad >= 1; pad--) {          /* pads 3, 2, 1 (the ROM's order), then pad 0's X range */
        pad_calib[pad].x = 70;
        pad_calib[pad].y = 70;
    }
    pad_calib[0].x = 70;
    if (mutex_made == 0) {
        pad_calib[0].y = 70;
        mutex_made = 1;
        rom_osCreateMesgQueue(0x801497A8u, 0x80152730u, 1);
        rom_osSendMesg(0x801497A8u, 0, 0);
    }
    while (bitpattern == 128)
        pp_spin();   /* ROM: lbu t9 / beql t9,v0,self, ended by another thread (pp_spin_hook) */
    pp_controller_poll();
}

PPRet pp_thunk_input_init(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_input_init();
    return r;
}
const PPPortInfo pp_info_input_init = { "input_init", 0x800E7038u, "", 'v', 32, pp_thunk_input_init, 'g' };
