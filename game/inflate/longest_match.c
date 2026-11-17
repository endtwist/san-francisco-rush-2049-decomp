/*
 * longest_match — zlib longest_match: find the longest earlier match.
 *
 * Follows the hash chain starting at cur_match through the window of the
 * deflate state `s`, comparing the string at strstart (up to 258 bytes)
 * against each candidate and remembering the longest in match_start. The
 * search starts from prev_length, stops at nice_match, when the chain
 * reaches the limit (strstart - (w_size - 262)) or after max_chain_length
 * steps; the chain budget is quartered when prev_length already reaches
 * good_match. Returns the best length, capped at lookahead.
 *
 * ROM: 0x800AA224 (552 bytes)
 */
#include "pp_rt.h"

u32 pp_longest_match(u32 s, u16 cur_match);

u32 pp_longest_match(u32 s, u16 cur_match)
{
    {
        u32 chain_length = pp_ld_u32(s + 100 /*internal_state.max_chain_length*/);
        u32 scan = pp_ld_u32(s + 32 /*internal_state.window*/) + pp_ld_u32(s + 84 /*internal_state.strstart*/) * 1u;
        u32 match;
        s32 len;
        s32 best_len = (s32)pp_ld_u32(s + 96 /*internal_state.prev_length*/);
        s32 nice_match = pp_ld_s32(s + 116 /*internal_state.nice_match*/);
        u16 limit = (u16)(pp_ld_u32(s + 84 /*internal_state.strstart*/) > (u16)(pp_ld_u32(s + 20 /*internal_state.w_size*/) - (258 + 3 + 1)) ? pp_ld_u32(s + 84 /*internal_state.strstart*/) - (u16)(pp_ld_u32(s + 20 /*internal_state.w_size*/) - (258 + 3 + 1)) : (u32)0);
        u32 prev = pp_ld_u32(s + 40 /*internal_state.prev*/);
        u32 wmask = pp_ld_u32(s + 28 /*internal_state.w_mask*/);
        u32 strend = pp_ld_u32(s + 32 /*internal_state.window*/) + pp_ld_u32(s + 84 /*internal_state.strstart*/) * 1u + 258 * 1u;
        u8 scan_end1 = pp_ld_u8(scan + (u32)(best_len - 1) * 1u);
        u8 scan_end = pp_ld_u8(scan + (u32)best_len * 1u);
        ;
        if (pp_ld_u32(s + 96 /*internal_state.prev_length*/) >= pp_ld_u32(s + 112 /*internal_state.good_match*/))
            {
                chain_length = chain_length >> 2;
            }
        if ((u32)nice_match > pp_ld_u32(s + 92 /*internal_state.lookahead*/))
            nice_match = (s32)pp_ld_u32(s + 92 /*internal_state.lookahead*/);
        ;
        do
            {
                ;
                match = pp_ld_u32(s + 32 /*internal_state.window*/) + (u32)(s32)cur_match * 1u;
                if (pp_ld_u8(match + (u32)best_len * 1u) != scan_end || pp_ld_u8(match + (u32)(best_len - 1) * 1u) != scan_end1 || pp_ld_u8(match) != pp_ld_u8(scan) || pp_ld_u8(++match) != pp_ld_u8(scan + 1 * 1u))
                    continue;
                scan += 2 * 1u, match++;
                ;
                do
                    {
                    }
                while (pp_ld_u8(++scan) == pp_ld_u8(++match) && pp_ld_u8(++scan) == pp_ld_u8(++match) && pp_ld_u8(++scan) == pp_ld_u8(++match) && pp_ld_u8(++scan) == pp_ld_u8(++match) && pp_ld_u8(++scan) == pp_ld_u8(++match) && pp_ld_u8(++scan) == pp_ld_u8(++match) && pp_ld_u8(++scan) == pp_ld_u8(++match) && pp_ld_u8(++scan) == pp_ld_u8(++match) && scan < strend);
                ;
                len = 258 - (s32)(strend - scan) / 1;
                scan = strend - 258 * 1u;
                if (len > best_len)
                    {
                        pp_st_u32(s + 88 /*internal_state.match_start*/, cur_match);
                        best_len = len;
                        if (len >= nice_match)
                            break;
                        scan_end1 = pp_ld_u8(scan + (u32)(best_len - 1) * 1u);
                        scan_end = pp_ld_u8(scan + (u32)best_len * 1u);
                    }
            }
        while ((cur_match = pp_ld_u16(prev + (cur_match & wmask) * 2u)) > limit && --chain_length != 0);
        if ((u32)best_len <= pp_ld_u32(s + 92 /*internal_state.lookahead*/))
            return (u32)best_len;
        return pp_ld_u32(s + 92 /*internal_state.lookahead*/);
    }
}

PPRet pp_thunk_longest_match(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_longest_match(a[0].v.i, (u16)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_longest_match = { "longest_match", 0x800AA224u, "ii", 'i', 32, pp_thunk_longest_match, 'g' };
