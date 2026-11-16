/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800AA224
 *   ROM addr : 0x800AA224   size: 552 bytes   image: game (0x80086A50)
 *   subsystem: inflate
 *   source   : SFRush2049-decomp/src/blob/groups/zlib_deflate/group.c (byte-matched; lock src/blob/groups/zlib_deflate/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800AA224.c (see docs/058). */
#include "pp_rt.h"

u32 pp_func_800AA224(u32 s, u16 cur_match);

/* func_800AA224 @ 0x800AA224: mechanically ported by port.py */
u32 pp_func_800AA224(u32 s, u16 cur_match)
{
    {
        u32 chain_length = (u32)(pp_ld_u32((s + 100 /*internal_state.max_chain_length*/)));
        u32 scan = (u32)(((u32)(pp_ld_u32((s + 32 /*internal_state.window*/))) + (u32)(pp_ld_u32((s + 84 /*internal_state.strstart*/))) * 1u));
        u32 match;
        s32 len;
        s32 best_len = (s32)(((s32)(pp_ld_u32((s + 96 /*internal_state.prev_length*/)))));
        s32 nice_match = (s32)(pp_ld_s32((s + 116 /*internal_state.nice_match*/)));
        u16 limit = (u16)(((u16)(((pp_ld_u32((s + 84 /*internal_state.strstart*/)) > ((u32)(((u16)(((pp_ld_u32((s + 20 /*internal_state.w_size*/)) - ((u32)((((258 + 3) + 1))))))))))) ? (pp_ld_u32((s + 84 /*internal_state.strstart*/)) - ((u32)(((u16)(((pp_ld_u32((s + 20 /*internal_state.w_size*/)) - ((u32)((((258 + 3) + 1))))))))))) : ((u32)(0))))));
        u32 prev = (u32)(pp_ld_u32((s + 40 /*internal_state.prev*/)));
        u32 wmask = (u32)(pp_ld_u32((s + 28 /*internal_state.w_mask*/)));
        u32 strend = (u32)(((u32)(((u32)(pp_ld_u32((s + 32 /*internal_state.window*/))) + (u32)(pp_ld_u32((s + 84 /*internal_state.strstart*/))) * 1u)) + (u32)(258) * 1u));
        u8 scan_end1 = (u8)(pp_ld_u8((scan + (u32)((best_len - 1)) * 1u)));
        u8 scan_end = (u8)(pp_ld_u8((scan + (u32)(best_len) * 1u)));
        ;
        if ((pp_ld_u32((s + 96 /*internal_state.prev_length*/)) >= pp_ld_u32((s + 112 /*internal_state.good_match*/))))
            {
                (chain_length = (u32)((u32)chain_length >> (2)));
            }
        if ((((u32)(nice_match)) > pp_ld_u32((s + 92 /*internal_state.lookahead*/))))
            (nice_match = (s32)(((s32)(pp_ld_u32((s + 92 /*internal_state.lookahead*/))))));
        ;
        do
            {
                ;
                (match = (u32)(((u32)(pp_ld_u32((s + 32 /*internal_state.window*/))) + (u32)(((s32)(cur_match))) * 1u)));
                if (((((((s32)(pp_ld_u8((match + (u32)(best_len) * 1u)))) != ((s32)(scan_end))) || (((s32)(pp_ld_u8((match + (u32)((best_len - 1)) * 1u)))) != ((s32)(scan_end1)))) || (((s32)(pp_ld_u8(match))) != ((s32)(pp_ld_u8(scan))))) || (((s32)(pp_ld_u8((++match)))) != ((s32)(pp_ld_u8((scan + (u32)(1) * 1u)))))))
                    continue;
                ((scan += (u32)(2) * 1u), (match++));
                ;
                do
                    {
                    }
                while ((((((((((((s32)(pp_ld_u8((++scan)))) == ((s32)(pp_ld_u8((++match))))) && (((s32)(pp_ld_u8((++scan)))) == ((s32)(pp_ld_u8((++match)))))) && (((s32)(pp_ld_u8((++scan)))) == ((s32)(pp_ld_u8((++match)))))) && (((s32)(pp_ld_u8((++scan)))) == ((s32)(pp_ld_u8((++match)))))) && (((s32)(pp_ld_u8((++scan)))) == ((s32)(pp_ld_u8((++match)))))) && (((s32)(pp_ld_u8((++scan)))) == ((s32)(pp_ld_u8((++match)))))) && (((s32)(pp_ld_u8((++scan)))) == ((s32)(pp_ld_u8((++match)))))) && (((s32)(pp_ld_u8((++scan)))) == ((s32)(pp_ld_u8((++match)))))) && (scan < strend)));
                ;
                (len = (s32)((258 - ((s32)((((s32)((u32)(strend) - (u32)(scan)) / 1)))))));
                (scan = (u32)(((u32)(strend) - (u32)(258) * 1u)));
                if ((len > best_len))
                    {
                        pp_st_u32((s + 88 /*internal_state.match_start*/), ((u32)(cur_match)));
                        (best_len = (s32)(len));
                        if ((len >= nice_match))
                            break;
                        (scan_end1 = (u8)(pp_ld_u8((scan + (u32)((best_len - 1)) * 1u))));
                        (scan_end = (u8)(pp_ld_u8((scan + (u32)(best_len) * 1u))));
                    }
            }
        while (((((s32)(((cur_match = (u16)(pp_ld_u16((prev + (u32)((((u32)(cur_match)) & wmask)) * 2u))))))) > ((s32)(limit))) && ((--chain_length) != ((u32)(0)))));
        if ((((u32)(best_len)) <= pp_ld_u32((s + 92 /*internal_state.lookahead*/))))
            return ((u32)(best_len));
        return pp_ld_u32((s + 92 /*internal_state.lookahead*/));
    }
}

PPRet pp_thunk_func_800AA224(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_func_800AA224((u32)a[0].v.i, (u16)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_func_800AA224 = { "func_800AA224", 0x800AA224u, "ii", 'i', 32, pp_thunk_func_800AA224, 'g' };
