/* game/tests/oracle_ui/support/hand_none.c — the wave-2 ui oracle has no hand-port adapters of its own (none of the batch's functions has a hand port).
 * pp_hand_install() is the one of the production library (runtime/hand_adapters.c, linked from libgamecore_ported.a with the boot layer the
 * ports name), no longer a no-op defined here. Not part of the build; kept for the record of the batch. */
#include "pp_rt.h"
