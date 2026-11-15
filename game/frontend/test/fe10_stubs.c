/* gamecore/frontend/test/fe10_stubs.c — link stubs of the fe10 oracle: the
 * host spin hook the ports reference (gamecore/race/race_load.c defines it in
 * the game build; NULL here: a gfx wait with tasks in flight faults loudly). */
#include "ported/rt/pp_rt.h"
void (*race_load_spin_hook)(void);
