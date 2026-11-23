/*
 * track_point_list_advance — steps to the next entry of the current track's point list.
 *
 * The list is chosen by the track selector track_index (plus 6 when hhigh is set). Its cursor
 * (debug_spawn_list_cursor[index]) is moved on by one and wraps to 0 at the list length (debug_spawn_list_len[index]). The entry at
 * the cursor in the list is stored in debug_spawn_section.
 *
 * The lists are constant tables of the program data (debug_spawn_list_addr holds each list's address, debug_spawn_list_len its length): the typed step
 * (spawn_list_step) takes them as a parameter, track_point_list_advance() reads them from the data tables and is the native entry of the ROM function.
 *
 * ROM: 0x800B9284 (136 bytes)
 */
#include "pp_rt.h"
#include "native/nat_idx.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_track_b6.h"

static void spawn_list_step(const s16 *const lists[12]);

static void spawn_list_step(const s16 *const lists[12])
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
    debug_spawn_section = lists[index][next];
}

/* the native entry (the ROM function takes no argument): the lists are read from the program data tables */
void track_point_list_advance(void);

void track_point_list_advance(void)
{
    s16 *lists[12];
    s32 k, j;

    for (k = 0; k < 12; k++) {
        s32 n = debug_spawn_list_len[k] > 0 ? debug_spawn_list_len[k] : 1;

        lists[k] = (s16 *)calloc((size_t)n, sizeof(s16));
        for (j = 0; j < n; j++)
            lists[k][j] = nt_get_s16(debug_spawn_list_addr[k] + 2u * (u32)j);
    }
    spawn_list_step((const s16 *const *)lists);
    for (k = 0; k < 12; k++)
        free(lists[k]);
}

PPRet pp_thunk_track_point_list_advance(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    track_point_list_advance();
    return r;
}
const PPPortInfo pp_info_track_point_list_advance = { "track_point_list_advance", 0x800B9284u, "", 'v', 32, pp_thunk_track_point_list_advance, 'g' };
