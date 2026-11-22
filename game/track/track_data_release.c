/*
 * track_data_release — releases the loaded track data.
 *
 * Clears the venue world-header entry word and the scene box word, runs player_xform_table_clear, releases the three resource
 * slots named by track_res_slots (id_0, id_8, id_10), then clears the venue load state: the 44 bytes at 0x80143A10 are the last
 * repeat button word, every field of venue_load and of track_res_slots, and the first word of the record at 0x80143A38.
 *
 * ROM: 0x800B912C (104 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "rom_calls.h"
#undef player_xform_table_clear   /* the converted function, called directly */
void player_xform_table_clear(void);
#undef res_slot_release   /* the converted function (race/res_slot_release.c), called directly */
void res_slot_release(s32 i);
#undef track_data_release   /* rom_calls.h: the registry call macro of this function */

void track_data_release(s32 arg0);

void track_data_release(s32 arg0)
{
    (void)arg0;
    venue_whdr_entries = 0;
    scene_boxes = 0;
    player_xform_table_clear();
    res_slot_release(track_res_slots.id_0);
    res_slot_release(track_res_slots.id_8);
    res_slot_release(track_res_slots.id_10);
    repeat[4].buttons = 0;
    memset(&venue_load, 0, sizeof venue_load);
    memset(&track_res_slots, 0, sizeof track_res_slots);
    unk_80143A38 = 0;
}

PPRet pp_thunk_track_data_release(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    track_data_release((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_track_data_release = { "track_data_release", 0x800B912Cu, "i", 'v', 32, pp_thunk_track_data_release, 'g' };
