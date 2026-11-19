/*
 * UpdateActiveObjects — runs the callbacks of the active object list.
 *
 * The list is blit_pool (hud.blit_active_count entries). Each blit whose callback (anim_func)
 * is set and whose name is not -1 is called with the blit as its argument. When the callback returns 0 the blit is removed with
 * RemoveBlit and the same list index is examined again.
 *
 * ROM: 0x800F733C (192 bytes)
 */
#include "pp_rt.h"
#include "native/nat_idx.h"
#include "native/types.h"
#include "native/nat.h"
#include "rom_calls.h"

#undef UpdateActiveObjects /* rom_calls.h: the registry call macro of this function */

void UpdateActiveObjects(void);

void UpdateActiveObjects(void)
{
    s32 i;

    for (i = 0; i < hud.blit_active_count; i++) {
        Blit *blit = blit_pool[nat_idx(i, 200)].blit;

        /* the callback is a game function address held in the blit (a computed call) */
        if (blit->anim_func != 0 && blit->name != 0xFFFFFFFFu &&
            (s32)pp_call_i(blit->anim_func, "i", "indirect", 1, pp_ai(nat_map_n64(blit))) == 0) {
            RemoveBlit(nat_map_n64(blit));
            i--;   /* the slot now holds another blit: examine the same index again */
        }
    }
}

PPRet pp_thunk_UpdateActiveObjects(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    UpdateActiveObjects();
    return r;
}
const PPPortInfo pp_info_UpdateActiveObjects = { "UpdateActiveObjects", 0x800F733Cu, "", 'v', 32, pp_thunk_UpdateActiveObjects, 'g' };
