/*
 * voiceAllocate — MusyX synth: picks a voice for a new sound.
 *
 * Arguments are the priority, the maximum number of instances of this macro
 * id, the id, and a flag for external (sound effect) voices. Two voice
 * classes are limited separately: sequenced voices (in use at 0x800504C3,
 * limit 0x8004FA19) and external voices (in use at 0x800504C2, limit
 * 0x8004FA1A). Returns -1 while allocation is locked (0x8004BE94). If the
 * number of instances of this id would pass the maximum, the oldest
 * unprotected one at an equal or lower priority is taken. Otherwise the head
 * of the free list is used, or, if the class is full or no voice is free,
 * the oldest unprotected voice at an equal or lower priority (of the same
 * class if it is full) is stolen; a voice whose own priority is above the
 * new one is never taken. The chosen voice is unlinked from the free list
 * (or its old class count reduced) and the new class count raised. Returns
 * the voice index, or -1.
 *
 * ROM: 0x8001F13C (1456 bytes)
 */
#include "pp_rt.h"
#include "records.h"

#define VOICE(i)   (0x8004BEB8u + (u32)(i) * 0x1A0u)
#define FIRST(l)   (0x80050548u + (u32)(l))
#define NEXTLV(l)  (0x80050648u + 4u * (u32)(l))
#define NEXTV(v)   (0x800504C8u + 4u * (u32)(v) + 1u)
#define FREEL(v)   (0x80050440u + 4u * (u32)(v))

s32 pp_voiceAllocate(u32 a0, u32 a1, u32 a2, u32 a3)
{
    const s32 prio = (s32)(a0 & 0xFF), maxinst = (s32)(a1 & 0xFF);
    const u32 id = a2 & 0xFFFF, music = a3 & 0xFF;
    s32 best = -1, cnt = 0, full = 0, lim;
    u32 lv, v;
    if (pp_ld_u8(0x8004BE94u))
        return -1;
    lim = pp_ld_u8(music ? 0x8004FA1Au : 0x8004FA19u);
    if (!(pp_ld_u8(music ? 0x800504C2u : 0x800504C3u) < lim) && lim < pp_ld_u8(0x8004FA18u))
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
    if (prio < pp_ld_u8(VOICE(best) + 0x2E))
        return -1;
L5C4:
    if (best == -1)
        return -1;
    {
        u32 e = FREEL(best);
        if (LDR(unk_80050440_4, e, active) == 1) {
            u32 p = LDR(unk_80050440_4, e, previous), n;
            if (p != 0xFF)
                pp_st_u8(FREEL(p) + 1, LDR(unk_80050440_4, e, next));
            else
                pp_st_u8(0x800504C0u, LDR(unk_80050440_4, e, next));
            n = LDR(unk_80050440_4, e, next);
            if (n != 0xFF)
                pp_st_u8(FREEL(n), LDR(unk_80050440_4, e, previous));
            if ((u32)best == pp_ld_u8(0x800504C1u))
                pp_st_u8(0x800504C1u, LDR(unk_80050440_4, e, previous));
            STR(unk_80050440_4, e, active, 0);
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

PPRet pp_thunk_voiceAllocate(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    r.i = (u32)pp_voiceAllocate(a[0].v.i, a[1].v.i, a[2].v.i, a[3].v.i);
    return r;
}
const PPPortInfo pp_info_voiceAllocate = { "voiceAllocate", 0x8001F13Cu, "iiii", 'i', 32, pp_thunk_voiceAllocate, 'o' };
