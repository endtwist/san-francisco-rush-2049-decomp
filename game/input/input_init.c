/*
 * input_init — first-call initialisation of the controller path, then the first poll.
 *
 * On the first call (init_done is 0) it sets the "contributes to the ANY words" and "stick drives the d-pad" flags of all players to
 * 1; every call sets the stick calibration ranges (pad_calib) to 70 and, the first time, creates the input mutex. It waits while
 * the osContInit bit pattern is 0x80, then runs controller_poll.
 *
 * ROM: 0x800E7038 (252 bytes)
 */
#include "native/types.h"
#include "native/nat_lock_ids.h"
void pp_player_mode_set(s32 player, s32 value);
void pp_player_state_set(s32 player, s32 value);


void pp_controller_poll(void);
void pp_input_init(void);

/* sets the "contributes to the ANY words" flag of every player */
static void players_state_set(s32 value)
{
    s32 i;

    for (i = 0; i < 4; i++)
        or_enable[i].enabled = (s8)value;
}

/* sets the "stick drives the d-pad" flag of every player */
static void players_mode_set(s32 value)
{
    s32 i;

    for (i = 0; i < 4; i++)
        stick_dpad[i].enabled = (s8)value;
}

void pp_input_init(void)
{
    s32 pad;

    if (init_done == 0) {
        players_state_set(1);
        players_mode_set(1);
    }
    init_done = 1;
    for (pad = 3; pad >= 1; pad--) {          /* pads 3, 2, 1, then pad 0's X range */
        pad_calib[pad].x = 70;
        pad_calib[pad].y = 70;
    }
    pad_calib[0].x = 70;
    if (mutex_made == 0) {
        pad_calib[0].y = 70;
        mutex_made = 1;
        nat_lock_create(NAT_LOCK_INPUT);
    }
    while (bitpattern == 128)
        pp_spin();   /* another thread ends the wait */
    pp_controller_poll();
}
