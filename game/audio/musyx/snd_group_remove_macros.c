/*
 * snd_group_remove_macros — MusyX: drops a reference on each macro id in the
 * 0xFFFF-terminated list `ids` with dataRemoveMacro().
 *
 * ROM: 0x800150C8 (88 bytes)
 */
#include "pp_rt.h"
#include "rom_calls.h"

void pp_snd_group_remove_macros(u32 ids);

void pp_snd_group_remove_macros(u32 ids)
{
    {
        u16 id;
        id = pp_ld_u16(ids);
        while (id != 65535)
            {
                dataRemoveMacro(id);
                id = pp_ld_u16(({ u32 _o = ids; ids += 2u; ids; }));
            }
    }
}

PPRet pp_thunk_snd_group_remove_macros(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_snd_group_remove_macros(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_snd_group_remove_macros = { "snd_group_remove_macros", 0x800150C8u, "i", 'v', 32, pp_thunk_snd_group_remove_macros, 'g' };
