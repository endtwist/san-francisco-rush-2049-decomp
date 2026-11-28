/*
 * track_point_list_advance — steps to the next entry of the current track's point list.
 *
 * The list is chosen by the track selector track_index (plus 6 when hhigh is set). Its cursor
 * (debug_spawn_list_cursor[index]) is moved on by one and wraps to 0 at the list length (debug_spawn_list_len[index]).
 * The entry at the cursor in the list is stored in debug_spawn_section.
 *
 * The lists are constant tables of the program data (debug_spawn_list_addr holds each list's address,
 * debug_spawn_list_len its length); only the chosen list is read, as the original reads it.
 *
 * ROM: 0x800B9284 (136 bytes)
 */
#include "native/types.h"
#include "native/nat_track_b6.h"

void track_point_list_advance(void);

void track_point_list_advance(void)
{
    s32 index;
    s32 next;

    if (hhigh)
        index = track_index + 6;
    else
        index = track_index;
    index = (s32)nat_idx(index, 12);
    next = debug_spawn_list_cursor[index] + 1;
    if (next < 0 || next >= debug_spawn_list_len[index])
        next = 0;
    debug_spawn_list_cursor[index] = (s16)next;
    debug_spawn_section = debug_spawn_list_addr[index][next];
}
