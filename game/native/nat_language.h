#ifndef NAT_LANGUAGE_H
#define NAT_LANGUAGE_H
/* The language setting (an s16, 0..5): language_id, the halfword just before ghost_group_size (the record the car model slot table's
 * index -1 would be; car ids start at 0, so no car slot uses it). */
#include "native/types.h"

static inline s16 nat_language_get(void) { return language_id; }
static inline void nat_language_set(s16 v) { language_id = v; }
#endif
