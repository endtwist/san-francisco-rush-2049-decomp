/*
 * find_best_gear — picks the lowest gear whose ratio product keeps the
 * scaled driveshaft speed below a limit.
 *
 * Starts at gear 1 and, while the gear is below 4, multiplies the
 * driveshaft angular velocity (+1052) by a per-gear ratio product (tune
 * and type values times a table entry at 0x80110EBC); if the result is not
 * below the second argument the gear goes up by one. The chosen gear is
 * stored in the model (+1012). The third argument is not used.
 *
 * Native: the model is a Car: the tuning and parameter records are Car.params / Car.tires (CarTuning.trans_ratio_gain, CarSpec.dwratio), the ratio
 * table gear_ratios.v[transmission_type * 6 + gear] (eight rows of six), the driveshaft speed dwangvel and the gear gear_3F4. The loop is the original
 * goto as a while.
 *
 * ROM: 0x800E313C (152 bytes)
 */
#include "pp_rt.h"
#include "native/nat_idx.h"
#include "native/types.h"
#include "native/nat.h"

void find_best_gear(Car *m, f32 limit, f32 unused);

/* find_best_gear @ 0x800E313C */
void find_best_gear(Car *m, f32 limit, f32 unused)
{
    (void)unused;
    m->gear = 1;
    while (m->gear < 4) {
        f32 product = (m->params->trans_ratio_gain * m->tires->dwratio) * gear_ratios.v[NAT_IDX(m->transmission_type * 6 + m->gear, 48)];
        f32 value = m->dwangvel * product;

        if (value < limit)
            break;
        m->gear = (s16)(m->gear + 1);
    }
}

PPRet pp_thunk_find_best_gear(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    find_best_gear((Car *)nat_map_host(a[0].v.i), a[1].v.f, a[2].v.f);
    return r;
}
const PPPortInfo pp_info_find_best_gear = { "find_best_gear", 0x800E313Cu, "iff", 'v', 32, pp_thunk_find_best_gear, 'g' };
