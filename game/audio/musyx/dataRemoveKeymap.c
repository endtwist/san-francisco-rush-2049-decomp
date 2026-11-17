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

s32 pp_dataRemoveKeymap(u16 id);

s32 pp_dataRemoveKeymap(u16 id)
{
    {
        s32 i;
        s32 j;
        pp_call_v(0x80014594u, "", "hwDisableIrq", 0);
        for (i = 0; i < pp_ld_s32(0x8003C610u) && id != pp_ld_u16(0x8003C618u + (u32)i * 8u + 4 /*.id*/); i++)
            {
            }
        if (i != pp_ld_s32(0x8003C610u))
            {
                if (({ u32 _t1 = 0x8003C618u + (u32)i * 8u + 6 /*.references*/; u16 _o = pp_ld_u16(_t1); u16 _n = (u16)(_o - 1); pp_st_u16(_t1, _n); _n; }) == 0)
                    {
                        for (j = i + 1; j < pp_ld_s32(0x8003C610u); j++)
                            {
                                pp_copy(0x8003C618u + (u32)(j - 1) * 8u, 0x8003C618u + (u32)j * 8u, 8u);
                            }
                        pp_st_s32(0x8003C610u, pp_ld_s32(0x8003C610u) - 1);
                        pp_call_v(0x800145DCu, "", "hwEnableIrq", 0);
                        return 1;
                    }
            }
        pp_call_v(0x800145DCu, "", "hwEnableIrq", 0);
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
