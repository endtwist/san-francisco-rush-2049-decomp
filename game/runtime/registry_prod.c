/*
 * registry_prod — the production dispatch table of ROM-address calls.
 *
 * The game calls its functions directly. This table holds the one function that a ROM-address call
 * still reaches (mat3_copy). Hand adapters are installed over it at run time by pp_hand_install().
 *
 * ROM: none (C helper)
 */
#include "pp_registry.h"

extern const PPPortInfo pp_info_mat3_copy;

const PPPortInfo *const pp_registry[] = {
    &pp_info_mat3_copy,
};
const int pp_registry_count = (int)(sizeof pp_registry / sizeof pp_registry[0]);

/* install the hand adapters over this table */
void pp_hand_install(void);
void pp_registry_init_hook(void) { pp_hand_install(); }
