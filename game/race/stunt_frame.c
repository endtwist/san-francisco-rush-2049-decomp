/*
 * race_stunt_frame — the stunt-mode per-frame update.
 *
 * Runs in game mode 4, in place of the place display and the checkpoint check. For
 * each local player it counts the wheels touching, the airborne state and the
 * angular rates, runs the trick detectors (roll, spin, flip, endo, wheelie) and the
 * inlined spin, air-time and two-wheel checks, and gives score codes through
 * stunt_award: type 5 (twist) for the inlined spin check, type 6 (two-wheel) per
 * 0.15 s of two-wheel driving after the first 0.25 s, type 9 (air time) per second
 * beyond 5 s, and type 11 (land, which closes the combo) 1 s after landing with a
 * combo open. A wrecked or respawning car has its trick flags reset to 0x15000000. When
 * the race-over flag is set, a landing timer (ltimer) restarts whenever a player
 * still has a trick in progress; once none does, at 2.69 s it sets the round-over
 * flag.
 *
 * ROM: 0x800C2BE0 (2456 bytes)
 * Native: a player's trick record, car record, car and score record are stunt_tricks[i], game_car[i], cars[i] and stunt_scores[i]; the four wheels' surface codes
 * are the consecutive halfwords of the car's sviscode. The three flip flags are the words the detectors read (gfx_stunt_map_misc.x_rate_reversed and .unk_50,
 * scene_misc_state.z_rate_reversed). stunt_award and the detectors are direct calls (stunt_award reads its own stale local in the original; the converted one handles
 * it).
 *
 * dc-direct: 0x800C1B60=modes/stunt_award.c, 0x800C2944=modes/stunt_detect_roll.c, 0x800C26C4=modes/stunt_detect_spin.c, 0x800C2430=modes/stunt_detect_flip.c,
 * 0x800C220C=modes/stunt_detect_endo.c, 0x800C2004=modes/stunt_detect_wheelie.c
 */
#include <stddef.h>
#include <math.h>
#include "runtime/pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "rom_calls.h"

void pp_stunt_award(s32 idx, s32 code, s32 hits);
void pp_stunt_detect_roll(s32 idx);
void pp_stunt_detect_spin(s32 idx);
void pp_stunt_detect_flip(s32 idx);
void pp_stunt_detect_endo(s32 idx);
void pp_stunt_detect_wheelie(s32 idx);

_Static_assert(offsetof(Car, sviscode_3) == offsetof(Car, sviscode) + 3 * sizeof(u16), "the wheel surface codes are not four consecutive halfwords");

#define SURFACE_AIR 8                 /* a wheel's surface code when it touches nothing */
#define TRICK_TWO_WHEEL 0x00000001u
#define TRICK_SPIN_AIR 0x00000080u
#define TRICK_SPIN_DONE 0x00000070u
#define TRICK_AIR_TIME 0x00000100u
#define TRICK_ACTIVE 0x000001F7u      /* a trick in progress */
#define TRICK_SCORING 0x000001F0u
#define TRICK_RESET_MASK 0xC08FFFFFu
#define TRICK_RESET_VALUE 0x15000000

#define SCORE_TWIST 5
#define SCORE_TWO_WHEEL 6
#define SCORE_AIR_TIME 9
#define SCORE_LAND 11

#define RECORD_BOOST_BIT 0x00100000u  /* CarData.flags */

static void score(s32 i, s32 code)
{
    pp_stunt_award(i, code, 0);
}

static void flags_and(StuntTrick *p, u32 mask)
{
    p->flags = (s32)((u32)p->flags & mask);
}

static void flags_or(StuntTrick *p, u32 mask)
{
    p->flags = (s32)((u32)p->flags | mask);
}

/* inlined 0x800C2428: spin (sum of |rates| over the air phase >= pi with
 * at least two axes past 0.4713) */
static void spin_check(s32 i)
{
    StuntTrick *p = &NAT_AT(stunt_tricks, i);
    const CarData *c = &NAT_AT(game_car, i);

    if (p->flags & TRICK_SPIN_AIR) {
        s32 n = 0;

        if (g_mode_addr >= 3) {
            flags_and(p, ~TRICK_SPIN_AIR);
        } else if (g_mode_addr == 0) {
            p->spin_acc[0] = p->spin_acc[0] + fabsf(c->vx);
            p->spin_acc[1] = p->spin_acc[1] + fabsf(c->vy);
            p->spin_acc[2] = p->spin_acc[2] + fabsf(c->vz);
        }
        if (0.4712389f < p->spin_acc[0])
            n = 1;
        if (0.4712389f < p->spin_acc[1])
            n++;
        if (0.4712389f < p->spin_acc[2])
            n++;
        if (n >= 2 && 3.1415927f <= p->spin_acc[2] + (p->spin_acc[0] + p->spin_acc[1])) {
            flags_and(p, ~TRICK_SPIN_DONE);
            score(i, SCORE_TWIST);
            p->spin_acc[0] = 0.0f;
            p->spin_acc[1] = 0.0f;
            p->spin_acc[2] = 0.0f;
        }
    } else if (airborne != 0) {
        flags_or(p, TRICK_SPIN_AIR);
        p->spin_acc[0] = fabsf(c->vx);
        p->spin_acc[1] = fabsf(c->vy);
        p->spin_acc[2] = fabsf(c->vz);
    }
}

/* inlined 0x800C2420: air time (one score 9 per second beyond 5 s) */
static void air_time(s32 i)
{
    StuntTrick *p = &NAT_AT(stunt_tricks, i);

    if (p->flags & TRICK_AIR_TIME) {
        if (g_mode_addr > 0 || (NAT_AT(game_car, i).flags & RECORD_BOOST_BIT)) {
            f32 r;

            p->air_end = race_clock;
            r = p->air_end - p->air_start;
            flags_and(p, ~TRICK_AIR_TIME);
            while (r > 5.0f) {
                score(i, SCORE_AIR_TIME);
                r = r - 1.0f;
            }
        }
    } else if (g_mode_addr == 0) {
        flags_or(p, TRICK_AIR_TIME);
        p->air_end = -1.0f;
        p->air_start = race_clock;
    }
}

/* inlined 0x800C2418: two-wheel driving (score 6 per 0.15 s beyond 0.25 s) */
static void two_wheels(s32 i)
{
    StuntTrick *p = &NAT_AT(stunt_tricks, i);

    if (p->flags & TRICK_TWO_WHEEL) {
        if (g_mode_addr >= 3 || g_mode_addr < 2) {
            f32 r;

            p->two_wheel_end = race_clock;
            r = p->two_wheel_end - p->two_wheel_start;
            flags_and(p, ~TRICK_TWO_WHEEL);
            if (r > 0.25f) {
                r = r - 0.25f;
                while (r > 0.0f) {
                    score(i, SCORE_TWO_WHEEL);
                    r = r - 0.15f;
                }
            }
        }
    } else if (g_mode_addr == 2 && (wl == 2 || wr == 2)) {
        flags_or(p, TRICK_TWO_WHEEL);
        p->two_wheel_end = -1.0f;
        p->two_wheel_start = race_clock;
    }
}

/* sign of an angular rate against its pair of flags (bit a: positive
 * phase, bit b: negative phase); done is the detector's flag word */
static void flip(StuntTrick *p, f32 rate, u32 a, u32 b, s32 *done)
{
    if (((u32)p->flags & a) && rate < 0.0f) {
        flags_and(p, ~a);
        flags_or(p, b);
        *done = 1;
    } else if ((u32)p->flags & b) {
        if (rate >= 0.0f) {
            flags_and(p, ~b);
            flags_or(p, a);
            *done = 1;
        }
    }
}

/* a wheel that touches something counts for the car, its side and its end */
static void wheel(const Car *car, s32 which, s32 *side, s32 *end)
{
    if ((&car->sviscode[0])[which] != SURFACE_AIR) {
        g_mode_addr++;
        (*side)++;
        (*end)++;
    }
}

/* 0x800C2BE0 */
void race_stunt_frame(void);

void race_stunt_frame(void)
{
    s32 i;

    if (race_over.flag != 0) {
        s32 ok = 1;

        for (i = 0; i < num_humans; i++) {
            if (NAT_AT(stunt_tricks, i).flags & TRICK_ACTIVE) {
                ltimer = 0.0f;
                ok = 0;
            }
        }
        if (ok) {
            ltimer = ltimer + tick_dt;
            if (2.69f <= ltimer)
                roundover = 1;
        }
    }
    for (i = 0; i < num_humans; i++) {
        StuntTrick *p = &NAT_AT(stunt_tricks, i);
        CarData *c = &NAT_AT(game_car, i);
        Car *h = &NAT_AT(cars, i);
        StuntScore *s = &NAT_AT(stunt_scores, i);

        if ((p->flags & TRICK_SCORING) && h->wing_deployed != 0)
            s->wing = s->wing + tick_dt;
        if (((u32)p->flags & TRICK_RESET_MASK) && (c->clear != 0 || h->respawn != -1)) {
            p->flags = TRICK_RESET_VALUE;
            continue;
        }
        g_f728_addr = 0;
        g_f730_addr = 0;
        wr = 0;
        wl = 0;
        g_mode_addr = 0;
        wheel(h, 0, &wl, &g_f730_addr);
        wheel(h, 1, &wr, &g_f730_addr);
        wheel(h, 2, &wl, &g_f728_addr);
        wheel(h, 3, &wr, &g_f728_addr);
        airborne = g_mode_addr < 3 && c->clear == 0 && h->respawn == -1;
        rates.x_rate = fabsf(c->vx);
        rates.y_rate = fabsf(c->vy);
        rates.z_rate = fabsf(c->vz);
        scene_misc_state.z_rate_reversed = 0;
        gfx_stunt_map_misc.y_rate_reversed = 0;
        gfx_stunt_map_misc.x_rate_reversed = 0;
        flip(p, c->vx, 0x01000000u, 0x02000000u, &gfx_stunt_map_misc.x_rate_reversed);
        flip(p, c->vy, 0x04000000u, 0x08000000u, &gfx_stunt_map_misc.y_rate_reversed);
        flip(p, c->vz, 0x10000000u, 0x20000000u, &scene_misc_state.z_rate_reversed);
        pp_stunt_detect_roll(i);
        pp_stunt_detect_spin(i);
        pp_stunt_detect_flip(i);
        spin_check(i);
        air_time(i);
        two_wheels(i);
        pp_stunt_detect_endo(i);
        pp_stunt_detect_wheelie(i);
        if (p->flags & TRICK_ACTIVE) {
            p->combo_start = -1.0f;
        } else if (g_mode_addr >= 3) {
            if (s->count == 0)
                s->wing = 0.0f;
            if (p->combo_start == -1.0f && s->count != 0)
                p->combo_start = race_clock;
        }
        if (g_mode_addr >= 3 && s->count != 0) {
            if (p->air_end != -1.0f && race_clock - p->air_end > 1.0f) {
                p->air_end = -1.0f;
                score(i, SCORE_LAND);
            }
        }
        c->flags &= 0xFFEFFFFFu;
    }
}

PPRet pp_thunk_race_stunt_frame(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    race_stunt_frame();
    return r;
}
const PPPortInfo pp_info_race_stunt_frame = { "race_stunt_frame", 0x800C2BE0u, "", 'v', 32, pp_thunk_race_stunt_frame, 'h' };
