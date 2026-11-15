/* gamecore/physics/test/pp_empty_registry.c — empty generated-port table for
 * the physics test binaries that link the pp runtime (ported/rt/pp_registry.c)
 * without the generated ports: every pp_call from a mirror hand port goes to
 * the linked fallback (loud stub in test_physics). */
#include "ported/rt/pp_rt.h"
const PPPortInfo *const pp_registry[] = { 0 };
const int pp_registry_count = 0;
void pp_hand_install(void) {}
