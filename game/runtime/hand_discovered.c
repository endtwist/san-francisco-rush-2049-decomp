/*
 * hand_discovered — the table of hand-port lists found in the game directories.
 *
 * pp_hand_discovered_register adds the PPPortInfo list returned by each subsystem's
 * hand_*_register function (audio, crash10, fe10, physai, playthru, render) to the hand table, tagged with the adapter file it came from.
 * The Makefile writes this file from the adapter files it finds.
 *
 * ROM: none (C helper)
 */
#include "pp_rt.h"
const PPPortInfo *const *hand_audio_register(void);
const PPPortInfo *const *hand_crash10_register(void);
const PPPortInfo *const *hand_fe10_register(void);
const PPPortInfo *const *hand_physai_register(void);
const PPPortInfo *const *hand_playthru_register(void);
const PPPortInfo *const *hand_render_register(void);
void pp_hand_discovered_register(void)
{
    pp_hand_add_list_from("game/audio/audio_adapters.c", hand_audio_register());
    pp_hand_add_list_from("game/crash/crash10_adapters.c", hand_crash10_register());
    pp_hand_add_list_from("game/frontend/fe10_adapters.c", hand_fe10_register());
    pp_hand_add_list_from("game/physics/physai_adapters.c", hand_physai_register());
    pp_hand_add_list_from("game/frontend/playthru_adapters.c", hand_playthru_register());
    pp_hand_add_list_from("game/render/render_adapters.c", hand_render_register());
}
