/*
 * track_data_release — releases the loaded track data.
 *
 * Clears the venue world-header entry word and the scene box word, runs player_xform_table_clear, releases the
 * three resource slots named by track_res_slots (world_hdr_slot, chunk_file_slot, gdat_slot), then clears the
 * venue load state: the last repeat button word, every field of venue_load and of track_res_slots, and
 * track_res_tail_word.
 *
 * ROM: 0x800B912C (104 bytes)
 */
#include <string.h>
#include "native/types.h"
void player_xform_table_clear(void);
void res_slot_release(s32 i);

void track_data_release(s32 unused);

void track_data_release(s32 unused)
{
    (void)unused;
    venue_whdr_entries = 0;
    scene_boxes = NULL;
    player_xform_table_clear();
    res_slot_release(track_res_slots.world_hdr_slot);
    res_slot_release(track_res_slots.chunk_file_slot);
    res_slot_release(track_res_slots.gdat_slot);
    repeat[4].buttons = 0;
    memset(&venue_load, 0, sizeof venue_load);
    memset(&track_res_slots, 0, sizeof track_res_slots);
    track_res_tail_word = 0;
}
