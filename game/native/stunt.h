/*
 * stunt.h -- the stunt award of the stunt detectors, on the native state.
 *
 * Each stunt_detect_* file of the original holds a private copy of stunt_award (ROM 0x800C1B60: a static function of the file, not a call
 * the registry sees). This is that function once, for the detector files that are converted in this lane: it books one trick of the
 * player's score record (stunt_scores[idx]) and, for the end-of-combo code 11, settles the combo and clears the player's detector record
 * (stunt_tricks[idx]). A code outside 0..9 and 11, or a player outside the four records, is a fault (ARRAY_AT): the original read an
 * uninitialised stack slot for code 10 and indexed past its tables for the rest.
 *
 * The memset of the detector record clears the whole native record.
 */
#ifndef NATIVE_STUNT_H
#define NATIVE_STUNT_H
#include "pp_rt.h"
#include "native/types.h"
#include "native/layout.h"
#include "native/array_bounds.h"

static inline void stunt_award_apply(s32 idx, s32 code)
{
    StuntScore *p = &ARRAY_AT(stunt_scores, idx);
    s32 points = 0;
    s32 hits;
    s32 i;

    p->flag = 0;
    p->active = 1;
    p->time = race_clock;
    if (code != 11) {
        s16 *count = &ARRAY_AT(p->cnt, code);

        if (*count == 0 && p->count > 0) {
            p->mult = p->mult + 1;
            p->new_types = p->new_types + 1;
        }
        *count = (s16)(*count + 1);
    }
    if (code != p->lastcode) {
        p->lastcode = code;
        p->count = p->count + 1;
    }
    switch (code) {
    case 0: case 1: case 2: case 3: case 4: case 7: case 8:
        points = 5;
        break;
    case 5: case 6:
        points = 3;
        break;
    case 9:
        points = 5;
        break;
    case 11:
        p->flag = 1;
        points = 0;
        break;
    }
    p->cur = p->cur + points;
    p->prev = p->mult;
    if (code == 11) {
        hits = 0;
        if (p->no_bonus == 0) {
            for (i = 0; i < 10; i++) {
                if (p->cnt[i] > 0) {
                    hits++;
                }
                p->hist[i] = (s16)(p->hist[i] + p->cnt[i]);
            }
            if ((p->cnt[0] != 0 || p->cnt[1] != 0 || p->cnt[2] != 0 || p->cnt[3] != 0 || p->cnt[4] != 0)
                && p->wing <= 1.0f && (hits == 1 || (hits == 2 && p->cnt[9] != 0))) {
                if (p->cnt[4] != 0) {
                    p->msg = 11;
                    p->mult = p->mult + 15;
                } else if (p->cnt[0] != 0 || p->cnt[1] != 0) {
                    p->mult = p->mult + 25;
                    p->msg = 13;
                } else {
                    p->mult = p->mult + 25;
                    p->msg = 12;
                }
            } else if (p->cnt[9] != 0 || p->cnt[5] != 0 || p->cnt[0] != 0 || p->cnt[1] != 0 || p->cnt[2] != 0
                       || p->cnt[3] != 0 || p->cnt[4] != 0) {
                if (p->wing == 0.0f) {
                    p->mult = p->mult + 7;
                    p->wing_msg = 1;
                } else if (p->wing <= 3.0f) {
                    p->mult = p->mult + 2;
                    p->wing_msg = 2;
                }
            }
            if (hits >= 3) {
                p->msg = (s8)hits;
                switch (hits) {
                case 3: p->mult = p->mult + 10; break;
                case 4: p->mult = p->mult + 20; break;
                case 5: p->mult = p->mult + 40; break;
                case 6: p->mult = p->mult + 60; break;
                case 7: p->mult = p->mult + 80; break;
                case 8: p->mult = p->mult + 100; break;
                case 9: p->mult = p->mult + 500; break;
                case 10: p->mult = p->mult + 1000; break;
                }
            }
            if (p->mult >= 2) {
                p->cur = p->cur * p->mult;
            }
            p->key = p->key + p->cur;
            if (p->best < p->cur) {
                p->best = p->cur;
            }
        }
        p->msg_prev = p->msg;
        p->last = p->cur;
        p->wing_msg_prev = p->wing_msg;
        for (i = 0; i < 10; i++) {
            p->prevcnt[i] = p->cnt[i];
            p->cnt[i] = 0;
        }
        p->msg = 0;
        p->wing_msg = 0;
        p->mult = 1;
        p->new_types = 0;
        p->count = 0;
        p->cur = 0;
        p->wing = 0.0f;
        memset(&ARRAY_AT(stunt_tricks, idx), 0, sizeof ARRAY_AT(stunt_tricks, idx));   /* the N64 record is 124 bytes; its one unused word has no member */
        ARRAY_AT(stunt_tricks, idx).flags = ARRAY_AT(stunt_tricks, idx).flags | 352321536;
    }
}

#endif
