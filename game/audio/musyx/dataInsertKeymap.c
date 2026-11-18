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
#include "state.h"
#include "rom_calls.h"

s32 pp_dataInsertKeymap(u16 id, u32 payload);

s32 pp_dataInsertKeymap(u16 id, u32 payload)
{
    {
        s32 i;
        s32 j;
        hwDisableIrq();
        for (i = 0; i < LD(data_registry.keymap_count) && LD(arr_8003C618, i, id) < id; i++)
            {
            }
        if (i < LD(data_registry.keymap_count))
            {
                if (LD(arr_8003C618, i, id) != id)
                    {
                        if (LD(data_registry.keymap_count) < 2048)
                            {
                                for (j = LD(data_registry.keymap_count) - 1; j >= i; j--)
                                    {
                                        pp_copy(0x8003C618u + (u32)(j + 1) * 8u, 0x8003C618u + (u32)j * 8u, 8u);
                                    }
                                ST(data_registry.keymap_count, LD(data_registry.keymap_count) + 1);
                            }
                        else
                            {
                                hwEnableIrq();
                                return 0;
                            }
                    }
                else
                    {
                        ST(arr_8003C618, i, references, (u16)(LD(arr_8003C618, i, references) + 1));
                        hwEnableIrq();
                        return 0;
                    }
            }
        else
            {
                if (LD(data_registry.keymap_count) < 2048)
                    {
                        ST(data_registry.keymap_count, LD(data_registry.keymap_count) + 1);
                    }
                else
                    {
                        hwEnableIrq();
                        return 0;
                    }
            }
        ST(arr_8003C618, i, payload, payload);
        ST(arr_8003C618, i, id, id);
        ST(arr_8003C618, i, references, 1);
        hwEnableIrq();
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
