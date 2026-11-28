/*
 * stunt_detect_wheelie — detects a wheelie and pays award type 7.
 *
 * Watches the front and rear wheel load measures of the player's car. It starts when the front wheels are light and the rear heavily loaded, and
 * keeps going while that holds; when it ends it pays one award per 0.15 s beyond the first 0.25 s. It uses bit 4 of the player's detector flags and
 * the start and end times (wheelie_start and wheelie_end) of the detector slice. The file holds a private copy of stunt_award (ROM
 * stunt_award).
 *
 * ROM: 0x800C2004 (520 bytes)  stunt_detect_wheelie
 * ROM: 0x800C1B60 (1188 bytes)  stunt_award
 * Native: the stunt award of the private copy is stunt_award_apply (native/stunt.h, shared by the converted detector files); cars[idx].wheel_gap[] are the wheel load measures.
 */
#include "native/stunt.h"

void pp_stunt_detect_wheelie(s32 idx);

void pp_stunt_detect_wheelie(s32 idx)
{
    StuntTrick *p = &ARRAY_AT(stunt_tricks, idx);
    Car *h = &ARRAY_AT(cars, idx);
    s32 fl = p->flags;
    f32 r;

    if (fl & 4) {
        if (g_mode_addr >= 3 || g_f730_addr > 0 || h->wheel_gap[2] > 0.75f || h->wheel_gap[3] > 0.75f
            || h->wheel_gap[0] < 1.0f || h->wheel_gap[1] < 1.0f) {
            p->flags = fl & ~4;
            p->wheelie_end = race_clock;
            r = p->wheelie_end - p->wheelie_start;
            if (r > 0.25f) {
                r = r - 0.25f;
                while (r > 0.0f) {
                    stunt_award_apply(idx, 7);
                    r = r - 0.15f;
                }
            }
        }
    } else if ((g_mode_addr == 2 && g_f728_addr == 2)
               || ((h->wheel_gap[2] < 0.75f || h->wheel_gap[3] < 0.75f) && h->wheel_gap[0] > 2.5f && h->wheel_gap[1] > 2.5f)) {
        p->flags = fl | 4;
        p->wheelie_start = race_clock;
        p->wheelie_end = -1.0f;
    }
}
