/* GENERATED FILE — build output of tools/port2/loop/gen.py. DO NOT EDIT.
 *   function : music_start_selected
 *   ROM addr : 0x800D6160   size: 304 bytes   batch: wave2/loop
 *   source   : SFRush2049-decomp/src/blob/groups/codex_mode_init_a18/group.c:music_start_selected (draft_c candidate, NOT byte-matched; sliced)
 *   generator: port.py 1.1 (c17a3b7533) via tools/port2 pre-pass
 * Bar: behavioural identity with the ROM (game/tests/oracle_loop/test.sh oracle).
 * Hand fixes go in game/audio/music_start_selected.c. */
#include "pp_rt.h"

void pp_music_start_selected(s32 mode);

/* music_start_selected @ 0x800D6160: mechanically ported by port.py */
void pp_music_start_selected(s32 mode)
{
    {
        s32 selected;
        s8 level;
        u32 seed;
        f32 amount;
        level = pp_ld_s8(0x80146108u + 12 * 1u);
        if (level)
            {
                selected = pp_ld_s32(0x8010FFD4u + (u32)pp_ld_s8(0x8014978Cu) * 4u);
                if (selected == -1)
                    {
                        do
                            {
                                seed = (u32)pp_ld_s32(0x8011735Cu) * 1103515245 + 12345;
                                pp_st_s32(0x8011735Cu, (s32)seed);
                                selected = pp_f2i_s32(((f32)(((s32)seed >> 16) & 32767) * 12.0f) / 32768.0f);
                            }
                        while (selected == 5);
                    }
                if (mode)
                    amount = 1.0f;
                else
                    amount = pp_ld_f32(0x801241A8u);
                pp_call_v(0x800C9210u, "ffii", "speed_set", 4, pp_af((f32)level / 1.0e1f), pp_af(amount), pp_ai(1), pp_ai(0));
                if (pp_ld_s8(0x80146108u + 14 * 1u) == 12)
                    pp_call_v(0x800C9194u, "ii", "sync_entry_register", 2, pp_ai((u32)selected), pp_ai(1));
                else
                    if (pp_ld_s8(0x80146108u + 14 * 1u) < 12)
                        pp_call_v(0x800C9194u, "ii", "sync_entry_register", 2, pp_ai((u32)(s32)pp_ld_s8(0x80146108u + 14 * 1u)), pp_ai(1));
            }
    }
}

PPRet pp_thunk_music_start_selected(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_music_start_selected((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_music_start_selected = { "music_start_selected", 0x800D6160u, "i", 'v', 32, pp_thunk_music_start_selected, 'g' };
