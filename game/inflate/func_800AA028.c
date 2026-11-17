/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800AA028
 *   ROM addr : 0x800AA028   size: 508 bytes   image: game (0x80086A50)
 *   subsystem: inflate
 *   source   : SFRush2049-decomp/src/blob/groups/zlib_deflate/group.c (byte-matched; lock src/blob/groups/zlib_deflate/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/inflate/func_800AA028.c (see docs/058). */
#include "pp_rt.h"

s32 pp_func_800AA028(u32 s, u32 dist, u32 lc);

/* func_800AA028 @ 0x800AA028: mechanically ported by port.py */
s32 pp_func_800AA028(u32 s, u32 dist, u32 lc)
{
    {
        pp_st_u16(pp_ld_u32(s + 5768 /*internal_state.d_buf*/) + pp_ld_u32(s + 5764 /*internal_state.last_lit*/) * 2u, (u16)dist);
        pp_st_u8(pp_ld_u32(s + 5756 /*internal_state.l_buf*/) + ({ u32 _t1 = s + 5764 /*internal_state.last_lit*/; u32 _o = pp_ld_u32(_t1); u32 _n = _o + 1; pp_st_u32(_t1, _n); _o; }) * 1u, (u8)lc);
        if (dist == 0)
            {
                pp_st_u16(s + 120 /*internal_state.dyn_ltree*/ + lc * 4u + 0 /*ct_data_s.fc*/ + 0 /*.freq*/, (u16)(pp_ld_u16(s + 120 /*internal_state.dyn_ltree*/ + lc * 4u + 0 /*ct_data_s.fc*/ + 0 /*.freq*/) + 1));
            }
        else
            {
                pp_st_u32(s + 5784 /*internal_state.matches*/, pp_ld_u32(s + 5784 /*internal_state.matches*/) + 1);
                dist--;
                ;
                ({ u32 _t4 = s + 120 /*internal_state.dyn_ltree*/ + (u32)(pp_ld_u8(0x80152468u + lc * 1u) + 256 + 1) * 4u + 0 /*ct_data_s.fc*/ + 0 /*.freq*/; u16 _o = pp_ld_u16(_t4); u16 _n = (u16)(_o + 1); pp_st_u16(_t4, _n); _o; });
                ({ u32 _t5 = s + 2412 /*internal_state.dyn_dtree*/ + (u32)(dist < 256 ? (s32)pp_ld_u8(0x80152260u + dist * 1u) : (s32)pp_ld_u8(0x80152260u + (256 + (dist >> 7)) * 1u)) * 4u + 0 /*ct_data_s.fc*/ + 0 /*.freq*/; u16 _o = pp_ld_u16(_t5); u16 _n = (u16)(_o + 1); pp_st_u16(_t5, _n); _o; });
            }
        if (pp_ld_s32(s + 108 /*internal_state.level*/) > 2 && (pp_ld_u32(s + 5764 /*internal_state.last_lit*/) & 4095) == 0)
            {
                u32 out_length = pp_ld_u32(s + 5764 /*internal_state.last_lit*/) * 8;
                u32 in_length = (u32)((s32)pp_ld_u32(s + 84 /*internal_state.strstart*/) - pp_ld_s32(s + 68 /*internal_state.block_start*/));
                s32 dcode;
                for (dcode = 0; dcode < 30; dcode++)
                    {
                        out_length = out_length + pp_ld_u16(s + 2412 /*internal_state.dyn_dtree*/ + (u32)dcode * 4u + 0 /*ct_data_s.fc*/ + 0 /*.freq*/) * (u32)(5 + pp_ld_s32(0x8011E8FCu + (u32)dcode * 4u));
                    }
                out_length = out_length >> 3;
                ;
                if (pp_ld_u32(s + 5784 /*internal_state.matches*/) < pp_div_u32(pp_ld_u32(s + 5764 /*internal_state.last_lit*/), 2) && out_length < pp_div_u32(in_length, 2))
                    return 1;
            }
        return pp_ld_u32(s + 5764 /*internal_state.last_lit*/) == pp_ld_u32(s + 5760 /*internal_state.lit_bufsize*/) - 1;
    }
}

PPRet pp_thunk_func_800AA028(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_func_800AA028(a[0].v.i, a[1].v.i, a[2].v.i);
    return r;
}
const PPPortInfo pp_info_func_800AA028 = { "func_800AA028", 0x800AA028u, "iii", 'i', 32, pp_thunk_func_800AA028, 'g' };
