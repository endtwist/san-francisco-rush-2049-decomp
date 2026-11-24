/*
 * hand_discovered — the table of hand-port lists found in the game directories.
 *
 * pp_hand_discovered_register adds the PPPortInfo list returned by each subsystem's
 * hand_*_register function (audio, render) to the hand table, tagged with the adapter file it came from.
 * The Makefile writes this file from the adapter files it finds.
 *
 * ROM: none (C helper)
 */
#include "pp_rt.h"
const PPPortInfo *const *hand_audio_register(void);
const PPPortInfo *const *hand_render_register(void);
void pp_hand_discovered_register(void)
{
    pp_hand_add_list_from("game/audio/audio_adapters.c", hand_audio_register());
    pp_hand_add_list_from("game/render/render_adapters.c", hand_render_register());
}
