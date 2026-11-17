/*
 * dataInsertLayer — MusyX: registers a layer table, or takes another
 * reference on one.
 *
 * Keeps the layer table (count 0x8003CE18, 12-byte {payload, id, parameter,
 * references} entries at 0x8003CE20, at most 256) sorted by id under the
 * engine lock. `parameter` is the layer's entry count, returned by
 * dataGetLayer(). A new id is inserted with one reference and the call
 * returns 1; an id already present has its reference count incremented and
 * returns 0, as does a full table.
 *
 * ROM: 0x80015A0C (512 bytes)
 */
#include "pp_rt.h"

s32 pp_dataInsertLayer(u16 id, u32 payload, u16 parameter);

s32 pp_dataInsertLayer(u16 id, u32 payload, u16 parameter)
{
    {
        s32 i;
        s32 j;
        u32 entry;
        pp_call_v(0x80014594u, "", "hwDisableIrq", 0);
        for (i = 0; i < pp_ld_s32(0x8003CE18u) && pp_ld_u16(0x8003CE20u + (u32)i * 12u + 4 /*ResourceEntry.id*/) < id; ++i)
            {
            }
        if (i < pp_ld_s32(0x8003CE18u))
            {
                entry = 0x8003CE20u + (u32)i * 12u;
                if (pp_ld_u16(entry + 4 /*ResourceEntry.id*/) != id)
                    {
                        if (pp_ld_s32(0x8003CE18u) < 256)
                            {
                                for (j = pp_ld_s32(0x8003CE18u) - 1; j >= i; --j)
                                    {
                                        pp_copy(0x8003CE20u + (u32)(j + 1) * 12u, 0x8003CE20u + (u32)j * 12u, 12u);
                                    }
                                pp_st_s32(0x8003CE18u, pp_ld_s32(0x8003CE18u) + 1);
                            }
                        else
                            {
                                pp_call_v(0x800145DCu, "", "hwEnableIrq", 0);
                                return 0;
                            }
                    }
                else
                    {
                        pp_st_u16(entry + 8 /*ResourceEntry.references*/, (u16)(pp_ld_u16(entry + 8 /*ResourceEntry.references*/) + 1));
                        pp_call_v(0x800145DCu, "", "hwEnableIrq", 0);
                        return 0;
                    }
            }
        else
            if (pp_ld_s32(0x8003CE18u) < 256)
                {
                    entry = 0x8003CE20u + (u32)i * 12u;
                    pp_st_s32(0x8003CE18u, pp_ld_s32(0x8003CE18u) + 1);
                }
            else
                {
                    pp_call_v(0x800145DCu, "", "hwEnableIrq", 0);
                    return 0;
                }
        pp_st_u32(entry + 0 /*ResourceEntry.payload*/, payload);
        pp_st_u16(entry + 4 /*ResourceEntry.id*/, id);
        pp_st_u16(entry + 6 /*ResourceEntry.parameter*/, parameter);
        pp_st_u16(entry + 8 /*ResourceEntry.references*/, 1);
        pp_call_v(0x800145DCu, "", "hwEnableIrq", 0);
        return 1;
    }
}

PPRet pp_thunk_dataInsertLayer(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_dataInsertLayer((u16)a[0].v.i, a[1].v.i, (u16)a[2].v.i);
    return r;
}
const PPPortInfo pp_info_dataInsertLayer = { "dataInsertLayer", 0x80015A0Cu, "iii", 'i', 32, pp_thunk_dataInsertLayer, 'g' };
