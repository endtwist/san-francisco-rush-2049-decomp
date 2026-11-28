/*
 * find_best_gear -- picks the lowest gear whose ratio product keeps the scaled driveshaft speed below a limit.
 *
 * Starts at gear 1 and, while the gear is below 4, multiplies the driveshaft angular velocity (dwangvel) by a per-gear ratio product (the tuning
 * record's trans_ratio_gain and the spec's dwratio times the entry of gear_ratios.v[transmission_type * 6 + gear]); if the result is not below the
 * second argument the gear goes up by one. The chosen gear is stored in the car's gear. The third argument is not used.
 *
 * ROM: 0x800E313C
 */
#include "native/array_idx.h"
#include "native/types.h"

void find_best_gear(Car *m, f32 limit, f32 unused);

void find_best_gear(Car *m, f32 limit, f32 unused)
{
    (void)unused;
    m->gear = 1;
    while (m->gear < 4) {
        f32 product = (m->params->trans_ratio_gain * m->tires->dwratio) * gear_ratios.v[ARRAY_IDX(m->transmission_type * 6 + m->gear, 48)];
        f32 value = m->dwangvel * product;

        if (value < limit)
            break;
        m->gear = (s16)(m->gear + 1);
    }
}
