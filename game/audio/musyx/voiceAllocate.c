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
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "rom_calls.h"

s32 pp_voiceAllocate(u32 a0, u32 a1, u32 a2, u32 a3);

/* the voice at index `v` (an index of the 32-voice table; a bad index is a fault, not a read of the next global) */
#define VOICE(v) (&NAT_AT(synth_voice_table, (v)))

/* voiceAllocate @ 0x8001F13C: see the header. The voice lists are the model's: the free list (voice_free_links, voice_pool.free_head),
 * the per-priority-level lists (voice_channel_head, arr_800504C8 links) and the ascending list of used levels (voice_group_list,
 * arr_80050648). */
s32 pp_voiceAllocate(u32 a0, u32 a1, u32 a2, u32 a3)
{
    const s32 prio = (s32)(a0 & 0xFF), maxinst = (s32)(a1 & 0xFF);
    const u32 id = a2 & 0xFFFF, music = a3 & 0xFF;
    s32 best = -1, cnt = 0, full = 0, lim;
    int take = 0;                       /* 1: the instance limit decided, `best` (maybe none) is the voice */
    u32 lv, v;
    if (voice_pool_8004BE94.alloc_locked)
        return -1;
    lim = music ? voice_pool.external_limit : voice_pool.sequenced_limit;
    if (!((music ? voice_pool.external_in_use : voice_pool.sequenced_in_use) < lim) && lim < snd_engine_8004FA18.voice_count)
        full = 1;
    if (maxinst < lim) {
        /* instances of this id on the levels up to prio: the count, and the oldest one that may be taken */
        lv = voice_group_list.head;
        if (lv != 0xFFFF && !(prio < (s32)lv)) {
            for (;;) {
                for (v = NAT_AT(voice_channel_head, lv).voice_index; v != 0xFF; v = NAT_AT(arr_800504C8, v).next) {
                    VoiceState *voice = VOICE(v);
                    if (voice->activeBD || voice->allocationBA != id)
                        continue;
                    cnt++;
                    if (full && voice->external4C != music)
                        continue;
                    if (voice->flags & 2u)
                        continue;
                    if (best == -1 || voice->age28 < VOICE(best)->age28)
                        best = (s32)v;
                }
                lv = NAT_AT(arr_80050648, lv).next;
                if (lv == 0xFFFF || prio < (s32)lv || best != -1)
                    break;
            }
        }
        if (!(cnt < maxinst)) {
            take = 1;
        } else {
            /* the remaining levels (no priority bound) only add to the count */
            if (lv != 0xFFFF) {
                do {
                    for (v = NAT_AT(voice_channel_head, lv).voice_index; v != 0xFF; v = NAT_AT(arr_800504C8, v).next) {
                        VoiceState *voice = VOICE(v);
                        if (voice->activeBD == 0 && voice->allocationBA == id)
                            cnt++;
                    }
                    lv = NAT_AT(arr_80050648, lv).next;
                } while (lv != 0xFFFF && cnt < maxinst);
            }
            if (!(cnt < maxinst))
                take = 1;
            else
                best = -1;
        }
    }
    if (!take) {
        v = voice_pool.free_head;
        if (v != 0xFF && !full) {
            best = (s32)v;
        } else {
            lv = voice_group_list.head;
            if (prio < (s32)lv)
                return -1;
            if (lv != 0xFFFF && !(prio < (s32)lv)) {
                for (;;) {
                    for (v = NAT_AT(voice_channel_head, lv).voice_index; v != 0xFF; v = NAT_AT(arr_800504C8, v).next) {
                        VoiceState *voice = VOICE(v);
                        if (voice->activeBD)
                            continue;
                        if (full && voice->external4C != music)
                            continue;
                        if (voice->flags & 2u)
                            continue;
                        if (best == -1 || voice->age28 < VOICE(best)->age28)
                            best = (s32)v;
                    }
                    lv = NAT_AT(arr_80050648, lv).next;
                    if (lv == 0xFFFF || prio < (s32)lv || best != -1)
                        break;
                }
            }
            if (best == -1)
                return -1;
        }
        if (prio < VOICE(best)->channel2E)
            return -1;
    }
    if (best == -1)
        return -1;
    {
        ChannelLink *link = &NAT_AT(voice_free_links, best);
        if (link->active == 1) {
            /* the voice is on the free list: unlink it */
            u32 p = link->previous, n;
            if (p != 0xFF)
                NAT_AT(voice_free_links, p).next = link->next;
            else
                voice_pool.free_head = link->next;
            n = link->next;
            if (n != 0xFF)
                NAT_AT(voice_free_links, n).previous = link->previous;
            if ((u32)best == voice_pool.free_tail)
                voice_pool.free_tail = link->previous;
            link->active = 0;
        } else if (VOICE(best)->external4C) {
            voice_pool.external_in_use = (u8)(voice_pool.external_in_use - 1);
        } else {
            voice_pool.sequenced_in_use = (u8)(voice_pool.sequenced_in_use - 1);
        }
    }
    if (music)
        voice_pool.external_in_use = (u8)(voice_pool.external_in_use + 1);
    else
        voice_pool.sequenced_in_use = (u8)(voice_pool.sequenced_in_use + 1);
    return best;
}

PPRet pp_thunk_voiceAllocate(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    r.i = (u32)pp_voiceAllocate(a[0].v.i, a[1].v.i, a[2].v.i, a[3].v.i);
    return r;
}
const PPPortInfo pp_info_voiceAllocate = { "voiceAllocate", 0x8001F13Cu, "iiii", 'i', 32, pp_thunk_voiceAllocate, 'o' };
