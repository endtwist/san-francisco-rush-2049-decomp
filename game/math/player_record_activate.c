/*
 * player_record_activate — activates a slot in the player table.
 *
 * `arg0` is the slot, `arg1` forces it. Without the force flag nothing happens unless
 * the slot's field at +1 is 5 and bit 0 of the per-slot word at 0x80156998 is set.
 * It then writes the slot number to byte +1 of the slot's record in the table at
 * 0x8014A118 (76-byte entries), copies words from the arrays at 0x80156978,
 * 0x80156998 and 0x80143A00 and two floats from 0x80156958 into the record, and
 * calls player_state_set(slot, 1).
 *
 * ROM: 0x800FD7E8 (244 bytes)
 */
#include "pp_rt.h"

void pp_player_record_activate(u32 arg0, s32 arg1);

/* player_record_activate @ 0x800FD7E8 */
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
