/*
 * voice_entity_alloc — takes a free voice entity from the free list.
 *
 * Returns 0 when the free list at 0x801461B0 is empty. Otherwise unlinks
 * its first entity (list_remove, ROM 0x8009211C), clears the byte at +8 of
 * the entity and returns it. The only caller is voice_play_3d.
 *
 * ROM: 0x800AED20 (68 bytes)
 */
#include "pp_rt.h"

u32 pp_voice_entity_alloc(void);

u32 pp_voice_entity_alloc(void)
{
    {
        u32 sp1C;
        if (pp_ld_u32(0x801461B0u + 8 * 1u) == 0)
            {
                return 0;
            }
        sp1C = pp_ld_u32(0x801461B0u + 8 * 1u);
        pp_call_v(0x8009211Cu, "ii", "list_remove", 2, pp_ai(0x801461B0u), pp_ai(pp_ld_u32(0x801461B0u + 8 * 1u)));
        pp_st_s8(sp1C + 8 * 1u, 0);
        return sp1C;
    }
}

PPRet pp_thunk_voice_entity_alloc(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_voice_entity_alloc();
    return r;
}
const PPPortInfo pp_info_voice_entity_alloc = { "voice_entity_alloc", 0x800AED20u, "", 'i', 32, pp_thunk_voice_entity_alloc, 'g' };
