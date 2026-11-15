/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800A928C
 *   ROM addr : 0x800A928C   size: 260 bytes   image: game (0x80086A50)
 *   subsystem: inflate
 *   source   : SFRush2049-decomp/src/blob/groups/zlib_deflate/group.c (byte-matched; lock src/blob/groups/zlib_deflate/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800A928C.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800A928C(u32 s, u32 tree, s32 k);

/* func_800A928C @ 0x800A928C: mechanically ported by port.py */
void pp_func_800A928C(u32 s, u32 tree, s32 k)
{
    {
        s32 v = (s32)(pp_ld_s32(((s + 2880 /*internal_state.heap*/) + (u32)(k) * 4u)));
        s32 j = (s32)((k << 1));
        while ((j <= pp_ld_s32((s + 5172 /*internal_state.heap_len*/))))
            {
                if (((j < pp_ld_s32((s + 5172 /*internal_state.heap_len*/))) && (((((s32)(pp_ld_u16((((tree + (u32)(pp_ld_s32(((s + 2880 /*internal_state.heap*/) + (u32)((j + 1)) * 4u))) * 4u) + 0 /*ct_data_s.fc*/) + 0 /*.freq*/)))) < ((s32)(pp_ld_u16((((tree + (u32)(pp_ld_s32(((s + 2880 /*internal_state.heap*/) + (u32)(j) * 4u))) * 4u) + 0 /*ct_data_s.fc*/) + 0 /*.freq*/))))) || (((((s32)(pp_ld_u16((((tree + (u32)(pp_ld_s32(((s + 2880 /*internal_state.heap*/) + (u32)((j + 1)) * 4u))) * 4u) + 0 /*ct_data_s.fc*/) + 0 /*.freq*/)))) == ((s32)(pp_ld_u16((((tree + (u32)(pp_ld_s32(((s + 2880 /*internal_state.heap*/) + (u32)(j) * 4u))) * 4u) + 0 /*ct_data_s.fc*/) + 0 /*.freq*/))))) && (((s32)(pp_ld_u8(((s + 5180 /*internal_state.depth*/) + (u32)(pp_ld_s32(((s + 2880 /*internal_state.heap*/) + (u32)((j + 1)) * 4u))) * 1u)))) <= ((s32)(pp_ld_u8(((s + 5180 /*internal_state.depth*/) + (u32)(pp_ld_s32(((s + 2880 /*internal_state.heap*/) + (u32)(j) * 4u))) * 1u)))))))))))
                    {
                        (j++);
                    }
                if ((((((s32)(pp_ld_u16((((tree + (u32)(v) * 4u) + 0 /*ct_data_s.fc*/) + 0 /*.freq*/)))) < ((s32)(pp_ld_u16((((tree + (u32)(pp_ld_s32(((s + 2880 /*internal_state.heap*/) + (u32)(j) * 4u))) * 4u) + 0 /*ct_data_s.fc*/) + 0 /*.freq*/))))) || (((((s32)(pp_ld_u16((((tree + (u32)(v) * 4u) + 0 /*ct_data_s.fc*/) + 0 /*.freq*/)))) == ((s32)(pp_ld_u16((((tree + (u32)(pp_ld_s32(((s + 2880 /*internal_state.heap*/) + (u32)(j) * 4u))) * 4u) + 0 /*ct_data_s.fc*/) + 0 /*.freq*/))))) && (((s32)(pp_ld_u8(((s + 5180 /*internal_state.depth*/) + (u32)(v) * 1u)))) <= ((s32)(pp_ld_u8(((s + 5180 /*internal_state.depth*/) + (u32)(pp_ld_s32(((s + 2880 /*internal_state.heap*/) + (u32)(j) * 4u))) * 1u))))))))))
                    break;
                pp_st_s32(((s + 2880 /*internal_state.heap*/) + (u32)(k) * 4u), pp_ld_s32(((s + 2880 /*internal_state.heap*/) + (u32)(j) * 4u)));
                (k = (s32)(j));
                (j = (s32)((s32)j << (1)));
            }
        pp_st_s32(((s + 2880 /*internal_state.heap*/) + (u32)(k) * 4u), v);
    }
}

PPRet pp_thunk_func_800A928C(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800A928C((u32)a[0].v.i, (u32)a[1].v.i, (s32)a[2].v.i);
    return r;
}
const PPPortInfo pp_info_func_800A928C = { "func_800A928C", 0x800A928Cu, "iii", 'v', 32, pp_thunk_func_800A928C, 'g' };
