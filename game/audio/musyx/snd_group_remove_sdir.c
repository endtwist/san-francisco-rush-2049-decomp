/*
 * snd_group_remove_sdir — MusyX: drops the sample references of a group.
 *
 * Calls dataRemoveSampleReference() for each id in the 0xFFFF-terminated
 * list `ids`, from the last id back to the first.
 *
 * ROM: 0x800152A8 (112 bytes)
 */
#include "pp_rt.h"
#include "rom_calls.h"

void pp_snd_group_remove_sdir(u32 ids);

void pp_snd_group_remove_sdir(u32 ids)
{
    {
        u32 end;
        end = ids;
        while (pp_ld_u16(end) != 65535)
            {
                ({ u32 _o = end; end += 2u; end; });
            }
        ({ u32 _o = end; end -= 2u; end; });
        while (end >= ids)
            {
                dataRemoveSampleReference(pp_ld_u16(end));
                ({ u32 _o = end; end -= 2u; end; });
            }
    }
}

PPRet pp_thunk_snd_group_remove_sdir(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_snd_group_remove_sdir(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_snd_group_remove_sdir = { "snd_group_remove_sdir", 0x800152A8u, "i", 'v', 32, pp_thunk_snd_group_remove_sdir, 'g' };
