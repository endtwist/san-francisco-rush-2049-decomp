/* gamecore/wave2/ui/support/hand_none.c — the wave-2 ui oracle installs no
 * hand-port adapters (none of the batch's functions has a hand port; the
 * wave-1 hand/hand_adapters.c pulls in gamecore/race). Validation only. */
#include "pp_rt.h"
void pp_hand_install(void) {}
