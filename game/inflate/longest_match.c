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
#include "native/types.h"
#include "deflate_native.h"
#include "native/nat.h"
#include "deflate_thunk.h"

u32 longest_match(internal_state *s, u16 cur_match);

/* longest_match @ 0x800AA224 */
u32 longest_match(internal_state *s, u16 cur_match)
{
    u32 chain_length = s->max_chain_length;
    const u8 *window = (const u8 *)s->window;
    const u8 *scan = window + s->strstart;
    const u8 *match;
    s32 len;
    s32 best_len = (s32)s->prev_length;
    s32 nice_match = s->nice_match;
    u16 limit = (u16)(s->strstart > (u16)(s->w_size - MIN_LOOKAHEAD) ? s->strstart - (u16)(s->w_size - MIN_LOOKAHEAD) : (u32)0);
    const u16 *prev = (const u16 *)s->prev;
    u32 wmask = s->w_mask;
    const u8 *strend = window + s->strstart + MAX_MATCH;
    u8 scan_end1 = scan[best_len - 1];
    u8 scan_end = scan[best_len];

    if (s->prev_length >= s->good_match)
        chain_length >>= 2;
    if ((u32)nice_match > s->lookahead)
        nice_match = (s32)s->lookahead;

    do {
        match = window + (s32)cur_match;
        if (match[best_len] != scan_end || match[best_len - 1] != scan_end1 || *match != *scan || *++match != scan[1])
            continue;
        scan += 2, match++;
        do {
        } while (*++scan == *++match && *++scan == *++match && *++scan == *++match && *++scan == *++match &&
                 *++scan == *++match && *++scan == *++match && *++scan == *++match && *++scan == *++match && scan < strend);
        len = MAX_MATCH - (s32)(strend - scan);
        scan = strend - MAX_MATCH;
        if (len > best_len) {
            s->match_start = cur_match;
            best_len = len;
            if (len >= nice_match)
                break;
            scan_end1 = scan[best_len - 1];
            scan_end = scan[best_len];
        }
    } while ((cur_match = prev[cur_match & wmask]) > limit && --chain_length != 0);

    if ((u32)best_len <= s->lookahead)
        return (u32)best_len;
    return s->lookahead;
}

PPRet pp_thunk_longest_match(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    internal_state *s = (internal_state *)nat_obj_at(NAT_SID_internal_state, a[0].v.i);
    DflBind win, prv;

    dfl_bind(&win, &s->window, 2 * s->w_size);
    dfl_bind16(&prv, &s->prev, 2 * s->w_size);
    r.i = longest_match(s, (u16)a[1].v.i);
    dfl_restore(&win);
    dfl_restore(&prv);
    dfl_flush(&win);
    dfl_flush(&prv);
    return r;
}
const PPPortInfo pp_info_longest_match = { "longest_match", 0x800AA224u, "ii", 'i', 32, pp_thunk_longest_match, 'g' };
