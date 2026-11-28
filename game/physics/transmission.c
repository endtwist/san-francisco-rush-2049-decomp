/*
 * transmission -- sets the gear ratio and total drive ratio of a car.
 *
 * transratio = the tuning record's trans_ratio_gain * the entry of gear_ratios.v[transmission_type * 6 + gear] (eight rows of six floats); totalratio
 * = the spec's dwratio (final drive) * transratio.
 *
 * ROM: 0x800E2C70
 */
#include "native/types.h"
#include "native/array_bounds.h"

void transmission(Car *m);

/* The table of ratios is eight rows of six, indexed transmission_type * 6 + gear with gear -1 (reverse) to 4, so the reverse ratio of row 0 is the float
 * in front of the model's gear_ratios (which starts with gear 0 of row 0): the ROM data word before the table (-3.1) that nothing writes. */
static f32 gear_ratio(s32 index)
{
    static const u32 reverse_row0_bits = 0xC0466666u;
    f32 reverse_row0;

    if (index == -1) {
        memcpy(&reverse_row0, &reverse_row0_bits, sizeof reverse_row0);
        return reverse_row0;
    }
    return ARRAY_AT(gear_ratios.v, index);
}

void transmission(Car *m)
{
    m->transratio = m->params->trans_ratio_gain * gear_ratio(m->transmission_type * 6 + m->gear);
    m->totalratio = m->tires->dwratio * m->transratio;
}
