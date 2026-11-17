/*
 * prim_alloc — allocates a polygon record and fills it.
 *
 * Finds the first inactive record in the pool at 0x8015B268 (88 bytes each, at
 * most 200; returns 0 if full), grows the pool count 0x801613B4 and its
 * high-water mark 0x8014269C when needed, stores `flags` (plus 0x400 and the
 * texture index `parameter` when `indexed`), then calls poly_record_set with the
 * vertex count `active`, positions `vertices`, and colour. Returns the record.
 *
 * ROM: 0x800A78BC (252 bytes)
 */
#include "pp_rt.h"

u32 pp_prim_alloc(s32 active, u32 vertices, u16 parameter, u32 color, u16 flags, s32 indexed);

u32 pp_prim_alloc(s32 active, u32 vertices, u16 parameter, u32 color, u16 flags, s32 indexed)
{
    {
        s32 i;
        u32 record;
        for (i = 0; i < pp_ld_s32(0x801613B4u); i++)
            {
                if (!pp_ld_s16(0x8015B268u + (u32)i * 88u + 0 /*Record88.active*/))
                    break;
            }
        if (i >= 200)
            return 0;
        record = 0x8015B268u + (u32)i * 88u;
        if (i >= pp_ld_s32(0x801613B4u))
            pp_st_s32(0x801613B4u, i + 1);
        if (pp_ld_s32(0x8014269Cu) < pp_ld_s32(0x801613B4u))
            pp_st_s32(0x8014269Cu, pp_ld_s32(0x801613B4u));
        pp_st_u16(record + 2 /*Record88.flags*/, flags);
        if (indexed)
            {
                pp_st_u16(record + 2 /*Record88.flags*/, (u16)(pp_ld_u16(record + 2 /*Record88.flags*/) | 1024));
                pp_st_u16(record + 4 /*Record88.parameter*/, parameter);
            }
        pp_call_v(0x8008C074u, "iiiiiii", "poly_record_set", 7, pp_ai(record), pp_ai((u32)active), pp_ai(vertices), pp_ai(parameter), pp_ai(color), pp_ai(0), pp_ai((u32)indexed));
        return record;
    }
}

PPRet pp_thunk_prim_alloc(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_prim_alloc((s32)a[0].v.i, a[1].v.i, (u16)a[2].v.i, a[3].v.i, (u16)a[4].v.i, (s32)a[5].v.i);
    return r;
}
const PPPortInfo pp_info_prim_alloc = { "prim_alloc", 0x800A78BCu, "iiiiii", 'i', 32, pp_thunk_prim_alloc, 'g' };
