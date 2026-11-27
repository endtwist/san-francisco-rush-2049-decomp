/*
 * hand_discovered — the table of hand-port lists found in the game directories.
 *
 * pp_hand_discovered_register adds the PPPortInfo list returned by each subsystem's
 * hand_*_register function (render) to the hand table, tagged with the adapter file it came from.
 * The Makefile writes this file from the adapter files it finds.
 *
 * ROM: none (C helper)
 */
#include "pp_registry.h"
const PPPortInfo *const *hand_render_register(void);
void pp_hand_discovered_register(void)
{
    pp_hand_add_list_from("game/render/render_adapters.c", hand_render_register());
}
