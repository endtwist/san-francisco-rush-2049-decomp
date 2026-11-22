/*
 * modes.h -- the converted game-mode functions (game/modes) that other directories call.
 */
#ifndef MODES_H
#define MODES_H
#include "pp_rt.h"

void pp_state_change_preprocess(void);
void pp_frame_submit_and_poll_inputs(void);
void pp_set_next_game_state(s32 state);
void circuit_session_rebuild(void);     /* the profile of the current player slot */
void init_state_begin(void);            /* the profile of the current player slot */
void unl_recompute(void);               /* the profiles of the four player slots */

#endif
