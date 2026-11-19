/*
 * stunt_detect_endo — detects an endo (a nose-down wheelie) and pays award type 8.
 *
 * Watches the front and rear wheel load measures of the player's car. It starts when
 * the rear wheels are light and the front heavily loaded, and keeps going while that
 * holds; when it ends it pays one award per 0.15 s beyond the first 0.25 s. It uses
 * bit 2 of the player's detector flags and the start and end times at +0x44 and +0x48
 * of the detector slice. The file holds a private copy of stunt_award (ROM 0x800C1B60).
 *
 * ROM: 0x800C220C (524 bytes)  stunt_detect_endo
 * ROM: 0x800C1B60 (1188 bytes)  stunt_award
 * Native: the stunt award of the private copy is nat_stunt_award (native/nat_stunt.h, shared by the converted detector files); cars[idx].wheel_gap[] are the wheel load measures.
 */
#include <math.h>
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat_bounds.h"
#include "native/nat_stunt.h"

void pp_stunt_detect_endo(s32 idx);

/* stunt_detect_endo @ 0x800C220C */
void pp_stunt_detect_endo(s32 idx)
{
    StuntTrick *p = &NAT_AT(stunt_tricks, idx);
    Car *h = &NAT_AT(cars, idx);
    s32 fl = p->flags_0;
    f32 r;

    if (fl & 2) {
        if (g_mode_addr >= 3 || g_f728_addr > 0 || h->wheel_gap[0] > 0.75f || h->wheel_gap[1] > 0.75f
            || h->wheel_gap[2] < 1.0f || h->wheel_gap[3] < 1.0f) {
            p->flags_0 = fl & ~2;
            p->t48 = race_clock;
            r = p->t48 - p->endo_start_44_;
            if (r > 0.25f) {
                r = r - 0.25f;
                while (r > 0.0f) {
                    nat_stunt_award(idx, 8);
                    r = r - 0.15f;
                }
            }
        }
    } else if ((g_mode_addr == 2 && g_f730_addr == 2)
               || ((h->wheel_gap[0] < 0.75f || h->wheel_gap[1] < 0.75f) && h->wheel_gap[2] > 2.5f)
               || h->wheel_gap[3] > 2.5f) {
        p->flags_0 = fl | 2;
        p->endo_start_44_ = race_clock;
        p->t48 = -1.0f;
    }
}

PPRet pp_thunk_stunt_detect_endo(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_stunt_detect_endo((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_stunt_detect_endo = { "stunt_detect_endo", 0x800C220Cu, "i", 'v', 32, pp_thunk_stunt_detect_endo, 'g' };
