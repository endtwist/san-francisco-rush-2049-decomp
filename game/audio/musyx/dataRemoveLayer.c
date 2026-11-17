/*
 * dataRemoveLayer — MusyX: drops a reference on a layer table.
 *
 * Under the engine lock, decrements the layer's reference count; when it
 * reaches 0 the entry is removed from the sorted table (0x8003CE20) by
 * shifting the rest down. Returns 1 only if the entry was removed, otherwise
 * 0.
 *
 * ROM: 0x80015C0C (348 bytes)
 */
#include "pp_rt.h"

s32 pp_dataRemoveLayer(u16 id);

s32 pp_dataRemoveLayer(u16 id)
{
    {
        s32 i;
        s32 j;
        pp_call_v(0x80014594u, "", "hwDisableIrq", 0);
        for (i = 0; i < pp_ld_s32(0x8003CE18u) && pp_ld_u16(0x8003CE20u + (u32)i * 12u + 4 /*.id*/) != id; i++)
            {
            }
        if (i != pp_ld_s32(0x8003CE18u))
            {
                if (({ u32 _t1 = 0x8003CE20u + (u32)i * 12u + 8 /*.references*/; u16 _o = pp_ld_u16(_t1); u16 _n = (u16)(_o - 1); pp_st_u16(_t1, _n); _n; }) == 0)
                    {
                        for (j = i + 1; j < pp_ld_s32(0x8003CE18u); j++)
                            {
                                pp_copy(0x8003CE20u + (u32)(j - 1) * 12u, 0x8003CE20u + (u32)j * 12u, 12u);
                            }
                        pp_st_s32(0x8003CE18u, pp_ld_s32(0x8003CE18u) - 1);
                        pp_call_v(0x800145DCu, "", "hwEnableIrq", 0);
                        return 1;
                    }
            }
        pp_call_v(0x800145DCu, "", "hwEnableIrq", 0);
        return 0;
    }
}

PPRet pp_thunk_dataRemoveLayer(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_dataRemoveLayer((u16)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_dataRemoveLayer = { "dataRemoveLayer", 0x80015C0Cu, "i", 'i', 32, pp_thunk_dataRemoveLayer, 'g' };
