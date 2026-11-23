/*
 * registry_prod — the production dispatch table of ROM-address calls.
 *
 * The game calls its functions directly. This table holds the four functions that the rom_calls.h
 * wrappers still reach by ROM address (vec3_length, mat3_copy, track_bounds_compute,
 * road_graph_link_build), sorted by address. Hand adapters are installed over it at run time by
 * pp_hand_install().
 *
 * ROM: none (C helper)
 */
#include "pp_rt.h"

extern const PPPortInfo pp_info_vec3_length;
extern const PPPortInfo pp_info_mat3_copy;
extern const PPPortInfo pp_info_track_bounds_compute;
extern const PPPortInfo pp_info_road_graph_link_build;

const PPPortInfo *const pp_registry[] = {
    &pp_info_vec3_length,
    &pp_info_mat3_copy,
    &pp_info_track_bounds_compute,
    &pp_info_road_graph_link_build,
};
const int pp_registry_count = (int)(sizeof pp_registry / sizeof pp_registry[0]);

/* install the hand adapters over this table */
void pp_hand_install(void);
void pp_registry_init_hook(void) { pp_hand_install(); }
