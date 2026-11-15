/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800B08FC
 *   ROM addr : 0x800B08FC   size: 396 bytes   image: game (0x80086A50)
 *   subsystem: audio
 *   source   : SFRush2049-decomp/src/blob/groups/codex_audio_frame_a5/group.c (byte-matched; lock src/blob/groups/codex_audio_frame_a5/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800B08FC.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800B08FC(s16 slot, s16 idx);
static s32 pp_func_8008B3A0(s16 arg0);

/* func_800B08FC @ 0x800B08FC: mechanically ported by port.py */
void pp_func_800B08FC(s16 slot, s16 idx)
{
    {
        u32 h;
        s32 k;
        s16 hd;
        if ((((pp_ld_s32(0x8014A110u) == 2) || (pp_ld_s32(0x8014A110u) == 6)) || (((h = (u32)(((((u32)(0x8014A250u))) + (u32)(slot) * 2056u))), (((s32)(pp_ld_s16((h + 1994 /*HudRec.s7CA*/)))) != 0)))))
            {
                pp_st_u32((((((u32)((((u32)((((u32)(((u32)((0x80152818u + (u32)(slot) * 952u)))) + (u32)(704) * 1u)))))))) + (u32)(idx) * 24u) + 20 /*SndSlot.cb*/), ((u32)(0)));
                return;
            }
        pp_st_u32(((((((u32)((((u32)((((u32)(((u32)((0x80152818u + (u32)(slot) * 952u)))) + (u32)(704) * 1u)))))))) + (u32)(idx) * 24u)) + 20 /*SndSlot.cb*/), ((u32)(0x80091874u)));
        pp_st_s16(((((((u32)((((u32)((((u32)(((u32)((0x80152818u + (u32)(slot) * 952u)))) + (u32)(704) * 1u)))))))) + (u32)(idx) * 24u)) + 8 /*SndSlot.slot*/), slot);
        pp_st_s32(((((((u32)((((u32)((((u32)(((u32)((0x80152818u + (u32)(slot) * 952u)))) + (u32)(704) * 1u)))))))) + (u32)(idx) * 24u)) + 12 /*SndSlot.idx*/), ((s32)(idx)));
        (k = (s32)((((((s32)(pp_ld_s8((0x80111299u + (u32)(((((s32)(slot)) * 13) + ((s32)(pp_ld_u8((h + 8 /*HudRec.b8*/)))))) * 1u)))) * 4) + ((s32)(idx))) + 226)));
        pp_st_s16(((((((u32)((((u32)((((u32)(((u32)((0x80152818u + (u32)(slot) * 952u)))) + (u32)(704) * 1u)))))))) + (u32)(idx) * 24u)) + 6 /*SndSlot.handle*/), ((s16)(((s32)pp_call_i(0x800AF5E0u, "iiiiiii", "save_slot_valid", 7, pp_ai((u32)(((s32)(pp_ld_u16((0x801427C0u + (u32)(k) * 2u)))))), pp_ai((u32)(15)), pp_ai((u32)(((s32)(pp_ld_s16((((((u32)((((u32)(((u32)((0x80152818u + (u32)(slot) * 952u)))) + (u32)(656) * 1u))))) + (u32)(idx) * 24u) + 6 /*SndSlot.handle*/)))))), pp_ai((u32)(0)), pp_ai((u32)(((s32)(slot)))), pp_ai((u32)((-1))), pp_ai((u32)(1)))))));
        (hd = (s16)(pp_ld_s16(((((((u32)((((u32)((((u32)(((u32)((0x80152818u + (u32)(slot) * 952u)))) + (u32)(704) * 1u)))))))) + (u32)(idx) * 24u)) + 6 /*SndSlot.handle*/))));
        pp_st_f32(((u32)(((pp_func_8008B3A0(hd) + 40)))), pp_ld_f32(0x80123C1Cu));
        pp_call_v(0x8008AE8Cu, "iii", "model_data_load", 3, pp_ai((u32)(pp_ld_s16(((((((u32)((((u32)((((u32)(((u32)((0x80152818u + (u32)(slot) * 952u)))) + (u32)(704) * 1u)))))))) + (u32)(idx) * 24u)) + 6 /*SndSlot.handle*/)))), pp_ai((u32)(1)), pp_ai((u32)(15)));
    }
}

PPRet pp_thunk_func_800B08FC(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800B08FC((s16)a[0].v.i, (s16)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_func_800B08FC = { "func_800B08FC", 0x800B08FCu, "ii", 'v', 32, pp_thunk_func_800B08FC, 'g' };

static /* func_8008B3A0 @ 0x8008B3A0: mechanically ported by port.py */
s32 pp_func_8008B3A0(s16 arg0)
{
    {
        return pp_ld_s32((((u32)((((u32)(((u32)(0x8012E708u))) + (u32)(((((s32)(arg0)) * 68))) * 1u))))));
    }
}
