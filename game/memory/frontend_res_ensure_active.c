/*
 * frontend_res_ensure_active — ensures resources 54, 58, 59 are active.
 *
 * Calls res_ensure_active for the ids 54, 58 and 59. The file includes a
 * private copy of res_ensure_active (0x800C9334).
 *
 * ROM: 0x800C937C (48 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
void pp_res_slot_activate(s32 index);
s32 bsp_resource_request(u32 id, u32 reload, u32 async, u32 kind, Heap *arena);
s32 pp_res_slot_find(s32 arg0, s8 arg1);

static void pp_res_ensure_active(s32 id);
void pp_frontend_res_ensure_active(void);

static /* res_ensure_active @ 0x800C9334 */
void pp_res_ensure_active(s32 id)
{
    {
        if (pp_res_slot_find(id, (s8)-1) < 0)
            {
                pp_res_slot_activate(bsp_resource_request((u32)id, 0, 0, 0, 0));
            }
    }
}

/* frontend_res_ensure_active @ 0x800C937C */
void pp_frontend_res_ensure_active(void)
{
    {
        pp_res_ensure_active(54);
        pp_res_ensure_active(58);
        pp_res_ensure_active(59);
    }
}

PPRet pp_thunk_frontend_res_ensure_active(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_frontend_res_ensure_active();
    return r;
}
const PPPortInfo pp_info_frontend_res_ensure_active = { "frontend_res_ensure_active", 0x800C937Cu, "", 'v', 32, pp_thunk_frontend_res_ensure_active, 'g' };
