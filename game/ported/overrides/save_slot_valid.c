/* OVERRIDE of save_slot_valid (ROM 0x800AF5E0, 176 bytes, subsystem modes) — hand-maintained.
 *   forked from: gen/modes/save_slot_valid.c
 *   generated-hash: 47c9c91759c2
 *   reason: 0x800AF5E0 returns the node index: v0 of its tail call 0x8008E26C survives the epilogue (ROM 0x800AF678 jal, 0x800AF680..0x800AF68C restore ra/sp only); the decomp types it void, so the port returned nothing and every caller (music_seq_load 0x800B15B4 node handles 0x80139320+64i, save_load_data, func_800B08FC/0A88, audio_frame_update) stored 0 -> car-select release freed node 0 (docs/082 item 2).
 * Replaces the generated body in the build and the registry (docs/058).
 * The return type is the fix (void -> s32, registry ret 'v' -> 'i'); otherwise keep the pp_save_slot_valid signature, pp_thunk_save_slot_valid and pp_info_save_slot_valid (origin 'o'). */
#include "pp_rt.h"

s32 pp_save_slot_valid(s32 id, s16 layer, s16 parent, s32 flags, s16 row, s16 col, s32 dynamic);

/* save_slot_valid @ 0x800AF5E0: mechanically ported by port.py */
s32 pp_save_slot_valid(s32 id, s16 layer, s16 parent, s32 flags, s16 row, s16 col, s32 dynamic)
{
    {
        u32 owner;
        if ((dynamic != 0))
            {
                (owner = (u32)(pp_call_i(0x800A7D6Cu, "", "func_800A7D6C", 0)));
            }
        else
            if ((((s32)(col)) == (-1)))
                {
                    (owner = (u32)(((u32)(0x8011418Cu))));
                    (flags = (s32)((s32)flags | (s32)(128)));
                }
            else
                {
                    (owner = (u32)(((u32)(pp_ld_u32((0x803B9AA0u + (u32)(((pp_div_s32(((s32)(row)), 13) * 12) + ((s32)(col)))) * 4u))))));
                }
        return ((s32)pp_call_i(0x8008E26Cu, "iiii", "func_8008E26C", 4, pp_ai((u32)(id)), pp_ai((u32)(owner)), pp_ai((u32)(parent)), pp_ai((u32)((((((((s32)(layer)) << 8)) ^ 3840)) | flags)))));
    }
}

PPRet pp_thunk_save_slot_valid(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_save_slot_valid((s32)a[0].v.i, (s16)a[1].v.i, (s16)a[2].v.i, (s32)a[3].v.i, (s16)a[4].v.i, (s16)a[5].v.i, (s32)a[6].v.i);
    return r;
}
const PPPortInfo pp_info_save_slot_valid = { "save_slot_valid", 0x800AF5E0u, "iiiiiii", 'i', 32, pp_thunk_save_slot_valid, 'o' };
