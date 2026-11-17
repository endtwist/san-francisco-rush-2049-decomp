/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : event_alloc
 *   ROM addr : 0x800D18D8   size: 164 bytes   image: game (0x80086A50)
 *   subsystem: physics
 *   source   : SFRush2049-decomp/src/blob/func_800D18D8.c (byte-matched; lock src/blob/func_800D18D8.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/memory/event_alloc.c (see docs/058). */
#include "pp_rt.h"

u32 pp_event_alloc(void);

/* event_alloc @ 0x800D18D8: mechanically ported by port.py */
u32 pp_event_alloc(void)
{
    {
        u32 node = pp_ld_u32(0x80149808u + 8 /*List16.head*/);
        pp_call_v(0x8009211Cu, "ii", "list_remove", 2, pp_ai(0x80149808u), pp_ai(node));
        pp_st_u8(node + 12 /*Node16.busy*/, 0);
        pp_st_u32(node + 8 /*Node16.value*/, (pp_ld_u32(0x80110258u) << (pp_ld_u32(0x801460F8u) & 31)) | (pp_ld_u32(node + 8 /*Node16.value*/) & pp_ld_u32(0x80146104u)));
        if (pp_ld_u32(0x80110258u) >= (~pp_ld_u32(0x80146104u) >> ((pp_ld_u32(0x801460F8u) + 1) & 31)))
            pp_st_u32(0x80110258u, 1);
        else
            pp_st_u32(0x80110258u, pp_ld_u32(0x80110258u) + 1);
        return node;
    }
}

PPRet pp_thunk_event_alloc(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_event_alloc();
    return r;
}
const PPPortInfo pp_info_event_alloc = { "event_alloc", 0x800D18D8u, "", 'i', 32, pp_thunk_event_alloc, 'g' };
