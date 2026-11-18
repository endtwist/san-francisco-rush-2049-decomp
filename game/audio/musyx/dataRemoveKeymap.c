/*
 * dataRemoveKeymap — MusyX: drops a reference on a keymap.
 *
 * Under the engine lock, decrements the keymap's reference count; when it
 * reaches 0 the entry is removed from the sorted table (0x8003C618) by
 * shifting the rest down. Returns 1 only if the entry was removed, otherwise
 * 0.
 *
 * ROM: 0x800158D8 (308 bytes)
 */
#include "pp_rt.h"
#include "state.h"
#include "rom_calls.h"

s32 pp_dataRemoveKeymap(u16 id);

s32 pp_dataRemoveKeymap(u16 id)
{
    {
        s32 i;
        s32 j;
        hwDisableIrq();
        for (i = 0; i < LD(data_registry.keymap_count) && id != LD(arr_8003C618, i, id); i++)
            {
            }
        if (i != LD(data_registry.keymap_count))
            {
                if (({ u32 _t1 = 0x8003C618u + (u32)i * 8u + 6 /*.references*/; u16 _o = pp_ld_u16(_t1); u16 _n = (u16)(_o - 1); pp_st_u16(_t1, _n); _n; }) == 0)
                    {
                        for (j = i + 1; j < LD(data_registry.keymap_count); j++)
                            {
                                pp_copy(0x8003C618u + (u32)(j - 1) * 8u, 0x8003C618u + (u32)j * 8u, 8u);
                            }
                        ST(data_registry.keymap_count, LD(data_registry.keymap_count) - 1);
                        hwEnableIrq();
                        return 1;
                    }
            }
        hwEnableIrq();
        return 0;
    }
}

PPRet pp_thunk_dataRemoveKeymap(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_dataRemoveKeymap((u16)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_dataRemoveKeymap = { "dataRemoveKeymap", 0x800158D8u, "i", 'i', 32, pp_thunk_dataRemoveKeymap, 'g' };
