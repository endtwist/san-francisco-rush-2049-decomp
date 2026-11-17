/* game/tests/oracle_musyx/rt/hand_stub.c — the musyx oracle has no hand-port
 * adapters (no gamecore hand port covers a MusyX function), so
 * pp_hand_install() installs nothing. */
#include "pp_rt.h"
void pp_hand_install(void) { pp_hand_table = NULL; }
