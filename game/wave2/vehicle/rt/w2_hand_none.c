/* gamecore/wave2/vehicle/rt/w2_hand_none.c — the wave-2 vehicle oracle links
 * the wave-1 runtime (gamecore/ported/rt, read-only) but none of the wave-1
 * hand-port adapters: there is no hand port of any vehicle-batch function, so
 * pp_hand_install() installs an empty table (no -x cross-check). */
#include "pp_rt.h"
void pp_hand_install(void) { pp_hand_table = 0; }
