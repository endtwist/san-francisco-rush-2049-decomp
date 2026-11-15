/* gamecore/race/test/pp_empty_registry.c — empty generated registry for the
 * race test drivers that link rt/pp_registry.c only for the shadow stack
 * (race.c keeps ROM frames there, e.g. race_rank_update). */
#include "pp_rt.h"
const PPPortInfo *const pp_registry[] = { 0 };
const int pp_registry_count = 0;
