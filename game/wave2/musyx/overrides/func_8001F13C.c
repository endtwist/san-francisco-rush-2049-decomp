/* gamecore/wave2/musyx/overrides/func_8001F13C.c — HAND decompilation (MusyX voice allocation).
 *   function : func_8001F13C   ROM addr 0x8001F13C   size 1456
 *   why      : no C anywhere in the matching repo; written from the disassembly
 *              (tools/port2/musyx/mdisasm.py func_8001F13C).
 *   what     : voice allocation: (prio u8, max instances u8, id u16, music u8) -> voice
 *              index or -1.  Voices 0x8004BEB8 + 0x1A0 * i (+0x24 flags bit 1 = protected,
 *              +0x28 u32 start time, +0x2E u8 priority, +0x4C u8 music, +0xBA u16 id,
 *              +0xBD u8 busy).  Priority chains: first voice per level u8 [0x80050548 +
 *              level], next level u16 [0x80050648 + 4 * level] (0xFFFF ends), lowest level
 *              u16 0x80050A48, next voice in a level u8 [0x800504C8 + 4 * v + 1] (0xFF ends).
 *              Free list 0x80050440 + 4 * v = {u8 prev, u8 next, u16 free}, head u8
 *              0x800504C0, tail u8 0x800504C1.  Voices in use: music u8 0x800504C2 / sfx u8
 *              0x800504C3 against the limits u8 0x8004FA1A / 0x8004FA19 (total 0x8004FA18).
 *              1. allocation locked (u8 0x8004BE94) -> -1;
 *              2. "class full" = in-use count >= class limit and the limit < total voices;
 *              3. if max instances < class limit: count the voices playing this id (levels
 *                 <= prio first, remembering the oldest unprotected one of the class, then
 *                 the rest); at the limit the oldest same-id voice is taken (or -1);
 *              4. else take the free-list head (unless the class is full) or steal the
 *                 oldest unprotected voice of level <= prio (of this class if full);
 *                 a voice whose own priority +0x2E is above prio is refused (-1);
 *              5. unlink the voice from the free list, or decrement its old class count;
 *                 increment the new class count.
 *              Control flow kept as in the ROM (labels = ROM addresses).
 */
#include "pp_rt.h"

#define VOICE(i)   (0x8004BEB8u + (u32)(i) * 0x1A0u)
#define FIRST(l)   (0x80050548u + (u32)(l))
#define NEXTLV(l)  (0x80050648u + 4u * (u32)(l))
#define NEXTV(v)   (0x800504C8u + 4u * (u32)(v) + 1u)
#define FREEL(v)   (0x80050440u + 4u * (u32)(v))

/* hand decompiled, not mechanically ported (marker for the mutation pass, tools/port/mutgate_w2.py body()) */
s32 pp_func_8001F13C(u32 a0, u32 a1, u32 a2, u32 a3)
{
    const s32 prio = (s32)(a0 & 0xFF), maxinst = (s32)(a1 & 0xFF);
    const u32 id = a2 & 0xFFFF, music = a3 & 0xFF;
    s32 best = -1, cnt = 0, full = 0, lim;
    u32 lv, v;
    if (pp_ld_u8(0x8004BE94u))
        return -1;
    lim = pp_ld_u8(music ? 0x8004FA1Au : 0x8004FA19u);
    if (!((s32)pp_ld_u8(music ? 0x800504C2u : 0x800504C3u) < lim) && lim < (s32)pp_ld_u8(0x8004FA18u))
        full = 1;
    if (!(maxinst < lim))
        goto L48C;
    /* L284: instance count + oldest same-id candidate on levels <= prio */
    lv = pp_ld_u16(0x80050A48u);
    if (lv != 0xFFFF && !(prio < (s32)lv)) {
        for (;;) {
            for (v = pp_ld_u8(FIRST(lv)); v != 0xFF; v = pp_ld_u8(NEXTV(v))) {
                u32 s4 = VOICE(v);
                if (pp_ld_u8(s4 + 0xBD) || pp_ld_u16(s4 + 0xBA) != id)
                    continue;
                cnt++;
                if (full && pp_ld_u8(s4 + 0x4C) != music)
                    continue;
                if (pp_ld_u32(s4 + 0x24) & 2u)
                    continue;
                if (best == -1 || pp_ld_u32(s4 + 0x28) < pp_ld_u32(VOICE(best) + 0x28))
                    best = (s32)v;
            }
            lv = pp_ld_u16(NEXTLV(lv));             /* L394 */
            if (lv == 0xFFFF || prio < (s32)lv || best != -1)
                break;
        }
    }
    /* L3B8 */
    if (!(cnt < maxinst))
        goto L5C4;
    /* count the remaining levels (no priority bound) */
    if (lv != 0xFFFF) {
        do {
            for (v = pp_ld_u8(FIRST(lv)); v != 0xFF; v = pp_ld_u8(NEXTV(v))) {
                u32 s4 = VOICE(v);
                if (pp_ld_u8(s4 + 0xBD) == 0 && pp_ld_u16(s4 + 0xBA) == id)
                    cnt++;
            }
            lv = pp_ld_u16(NEXTLV(lv));             /* L454 */
        } while (lv != 0xFFFF && cnt < maxinst);
    }
    if (!(cnt < maxinst))                           /* L474 */
        goto L5C4;
    best = -1;
L48C:
    v = pp_ld_u8(0x800504C0u);
    if (v != 0xFF && !full) {
        best = (s32)v;
        goto L5A8;
    }
    lv = pp_ld_u16(0x80050A48u);                    /* L4B0 */
    if (prio < (s32)lv)
        return -1;
    if (lv != 0xFFFF && !(prio < (s32)lv)) {
        for (;;) {
            for (v = pp_ld_u8(FIRST(lv)); v != 0xFF; v = pp_ld_u8(NEXTV(v))) {
                u32 s4 = VOICE(v);
                if (pp_ld_u8(s4 + 0xBD))
                    continue;
                if (full && pp_ld_u8(s4 + 0x4C) != music)
                    continue;
                if (pp_ld_u32(s4 + 0x24) & 2u)
                    continue;
                if (best == -1 || pp_ld_u32(s4 + 0x28) < pp_ld_u32(VOICE(best) + 0x28))
                    best = (s32)v;
            }
            lv = pp_ld_u16(NEXTLV(lv));             /* L578 */
            if (lv == 0xFFFF || prio < (s32)lv || best != -1)
                break;
        }
    }
    if (best == -1)                                 /* L598 */
        return -1;
L5A8:
    if (prio < (s32)pp_ld_u8(VOICE(best) + 0x2E))
        return -1;
L5C4:
    if (best == -1)
        return -1;
    {
        u32 e = FREEL(best);
        if (pp_ld_u16(e + 2) == 1) {
            u32 p = pp_ld_u8(e), n;
            if (p != 0xFF)
                pp_st_u8(FREEL(p) + 1, pp_ld_u8(e + 1));
            else
                pp_st_u8(0x800504C0u, pp_ld_u8(e + 1));
            n = pp_ld_u8(e + 1);
            if (n != 0xFF)
                pp_st_u8(FREEL(n), pp_ld_u8(e));
            if ((u32)best == pp_ld_u8(0x800504C1u))
                pp_st_u8(0x800504C1u, pp_ld_u8(e));
            pp_st_u16(e + 2, 0);
        } else if (pp_ld_u8(VOICE(best) + 0x4C)) {
            pp_st_u8(0x800504C2u, (u8)(pp_ld_u8(0x800504C2u) - 1));
        } else {
            pp_st_u8(0x800504C3u, (u8)(pp_ld_u8(0x800504C3u) - 1));
        }
    }
    if (music)                                      /* L690 */
        pp_st_u8(0x800504C2u, (u8)(pp_ld_u8(0x800504C2u) + 1));
    else
        pp_st_u8(0x800504C3u, (u8)(pp_ld_u8(0x800504C3u) + 1));
    return best;
}

PPRet pp_thunk_func_8001F13C(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    r.i = (u32)pp_func_8001F13C(a[0].v.i, a[1].v.i, a[2].v.i, a[3].v.i);
    return r;
}
const PPPortInfo pp_info_func_8001F13C = { "func_8001F13C", 0x8001F13Cu, "iiii", 'i', 32, pp_thunk_func_8001F13C, 'o' };
