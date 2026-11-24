/*
 * transmission -- sets the gear ratio and total drive ratio of a car.
 *
 * transratio = the tuning record's trans_ratio_gain * the entry of gear_ratios.v[transmission_type * 6 + gear] (eight rows of six floats); totalratio
 * = the spec's dwratio (final drive) * transratio.
 *
 * ROM: 0x800E2C70
 */
#include "native/nat_idx.h"
#include "native/types.h"

void transmission(Car *m);

void transmission(Car *m)
{
    m->transratio = m->params->trans_ratio_gain * gear_ratios.v[NAT_IDX(m->transmission_type * 6 + m->gear, 48)];
    m->totalratio = m->tires->dwratio * m->transratio;
}
