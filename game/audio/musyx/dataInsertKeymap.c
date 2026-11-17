/*
 * dataInsertKeymap — MusyX: registers a keymap, or takes another reference
 * on one.
 *
 * Keeps the keymap table (count 0x8003C610, 8-byte {payload, id, references}
 * entries at 0x8003C618, at most 2048) sorted by id under the engine lock. A
 * new id is inserted with one reference and the call returns 1; an id
 * already present has its reference count incremented and returns 0, as does
 * a full table.
 *
 * ROM: 0x80015720 (440 bytes)
 */
#include "pp_rt.h"

s32 pp_dataInsertKeymap(u16 id, u32 payload);

s32 pp_dataInsertKeymap(u16 id, u32 payload)
{
    {
        s32 i;
        s32 j;
        pp_call_v(0x80014594u, "", "hwDisableIrq", 0);
        for (i = 0; i < pp_ld_s32(0x8003C610u) && pp_ld_u16(0x8003C618u + (u32)i * 8u + 4 /*.id*/) < id; i++)
            {
            }
        if (i < pp_ld_s32(0x8003C610u))
            {
                if (pp_ld_u16(0x8003C618u + (u32)i * 8u + 4 /*.id*/) != id)
                    {
                        if (pp_ld_s32(0x8003C610u) < 2048)
                            {
                                for (j = pp_ld_s32(0x8003C610u) - 1; j >= i; j--)
                                    {
                                        pp_copy(0x8003C618u + (u32)(j + 1) * 8u, 0x8003C618u + (u32)j * 8u, 8u);
                                    }
                                pp_st_s32(0x8003C610u, pp_ld_s32(0x8003C610u) + 1);
                            }
                        else
                            {
                                pp_call_v(0x800145DCu, "", "hwEnableIrq", 0);
                                return 0;
                            }
                    }
                else
                    {
                        pp_st_u16(0x8003C618u + (u32)i * 8u + 6 /*.references*/, (u16)(pp_ld_u16(0x8003C618u + (u32)i * 8u + 6 /*.references*/) + 1));
                        pp_call_v(0x800145DCu, "", "hwEnableIrq", 0);
                        return 0;
                    }
            }
        else
            {
                if (pp_ld_s32(0x8003C610u) < 2048)
                    {
                        pp_st_s32(0x8003C610u, pp_ld_s32(0x8003C610u) + 1);
                    }
                else
                    {
                        pp_call_v(0x800145DCu, "", "hwEnableIrq", 0);
                        return 0;
                    }
            }
        pp_st_u32(0x8003C618u + (u32)i * 8u + 0 /*.payload*/, payload);
        pp_st_u16(0x8003C618u + (u32)i * 8u + 4 /*.id*/, id);
        pp_st_u16(0x8003C618u + (u32)i * 8u + 6 /*.references*/, 1);
        pp_call_v(0x800145DCu, "", "hwEnableIrq", 0);
        return 1;
    }
}

PPRet pp_thunk_dataInsertKeymap(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_dataInsertKeymap((u16)a[0].v.i, a[1].v.i);
    return r;
}
const PPPortInfo pp_info_dataInsertKeymap = { "dataInsertKeymap", 0x80015720u, "ii", 'i', 32, pp_thunk_dataInsertKeymap, 'g' };
