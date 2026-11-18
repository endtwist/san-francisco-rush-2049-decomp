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
#include "state.h"
#include "rom_calls.h"

s32 pp_dataRemoveLayer(u16 id);

s32 pp_dataRemoveLayer(u16 id)
{
    {
        s32 i;
        s32 j;
        hwDisableIrq();
        for (i = 0; i < LD(data_registry.layer_count) && LD(arr_8003CE20, i, id) != id; i++)
            {
            }
        if (i != LD(data_registry.layer_count))
            {
                if (({ u32 _t1 = 0x8003CE20u + (u32)i * 12u + 8 /*.references*/; u16 _o = pp_ld_u16(_t1); u16 _n = (u16)(_o - 1); pp_st_u16(_t1, _n); _n; }) == 0)
                    {
                        for (j = i + 1; j < LD(data_registry.layer_count); j++)
                            {
                                pp_copy(0x8003CE20u + (u32)(j - 1) * 12u, 0x8003CE20u + (u32)j * 12u, 12u);
                            }
                        ST(data_registry.layer_count, LD(data_registry.layer_count) - 1);
                        hwEnableIrq();
                        return 1;
                    }
            }
        hwEnableIrq();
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
