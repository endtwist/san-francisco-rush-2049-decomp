/* game/tests/oracle_loop/rt/w2_hand_stub.c — the wave2/loop oracle has no hand
 * ports to cross-check (none of the batch's functions has a validated hand
 * port), so pp_hand_install() is a no-op and pp_hand_table stays NULL. */
#include "pp_rt.h"
void pp_hand_install(void) {}
