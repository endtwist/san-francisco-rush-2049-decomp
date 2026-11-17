/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : player_record_activate
 *   ROM addr : 0x800FD7E8   size: 244 bytes   image: game (0x80086A50)
 *   subsystem: math
 *   source   : SFRush2049-decomp/src/blob/player_record_activate.c (byte-matched; lock src/blob/player_record_activate.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/math/player_record_activate.c (see docs/058). */
#include "pp_rt.h"

void pp_player_record_activate(u32 arg0, s32 arg1);

/* player_record_activate @ 0x800FD7E8: mechanically ported by port.py */
void pp_player_record_activate(u32 arg0, s32 arg1)
{
    {
        u32 r;
        u32 t;
        u32 e;
        if (arg1 != 0)
            {
                r = 0x8014A118u + arg0 * 76 * 1u;
                t = 0x80156998u + arg0 * 4u;
            }
        else
            {
                r = 0x8014A118u + arg0 * 76 * 1u;
                if (pp_ld_u8(r + 1 /*.active*/) != 5)
                    return;
                t = 0x80156998u + arg0 * 4u;
                if (!(pp_ld_s32(t) & 1))
                    return;
            }
        if (arg0)
            {
            }
        pp_st_u8(r + 1 /*.active*/, (u8)arg0);
        pp_st_s32(r + 8 /*.unk08*/, pp_ld_s32(0x80156978u + arg0 * 4u));
        pp_st_s32(r + 4 /*.unk04*/, pp_ld_s32(t));
        pp_st_s32(r + 12 /*.unk0C*/, pp_ld_s32(0x80143A00u + arg0 * 4u));
        e = 0x80156958u + arg0 * 8u;
        pp_st_f32(r + 16 /*.unk10*/, pp_ld_f32(e + 0 /*.unk0*/));
        pp_st_f32(r + 20 /*.unk14*/, pp_ld_f32(e + 4 /*.unk4*/));
        pp_call_v(0x800C9158u, "ii", "player_state_set", 2, pp_ai((u32)(s32)(arg0 & 255)), pp_ai(1));
    }
}

PPRet pp_thunk_player_record_activate(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_player_record_activate(a[0].v.i, (s32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_player_record_activate = { "player_record_activate", 0x800FD7E8u, "ii", 'v', 32, pp_thunk_player_record_activate, 'g' };
