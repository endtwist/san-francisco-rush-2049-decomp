/*
 * transmission — sets the gear ratio and total drive ratio of a car.
 *
 * ratio (car+0x428) = params[+0x0C] * the entry of the gear-ratio table at
 * 0x80110EC0 for the current gear (s16 +0x3F4) and the transmission type
 * byte (+9); total ratio (+0x42C) = params[+0xA4] (final drive) * ratio.
 *
 * Native: the car is a Car; gear_ratios.v[transmission_type * 6 + gear] (eight rows of six) is the table entry (the N64 address 0x80110EC0 + gear * 4 +
 * type * 24 is entry type * 6 + gear of the table of eight six-float rows), transratio and totalratio are +0x428 and +0x42C.
 *
 * ROM: 0x800E2C70 (80 bytes)
 */
#include "pp_rt.h"
#include "native/nat_idx.h"
#include "native/types.h"
#include "native/nat.h"

void transmission(Car *m);

/* transmission @ 0x800E2C70 */
void transmission(Car *m)
{
    m->transratio = m->params->trans_ratio_gain * gear_ratios.v[NAT_IDX(m->transmission_type * 6 + m->gear, 48)];
    m->totalratio = m->tires->dwratio * m->transratio;
}

PPRet pp_thunk_transmission(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    transmission((Car *)nat_map_host(a[0].v.i));
    return r;
}
const PPPortInfo pp_info_transmission = { "transmission", 0x800E2C70u, "i", 'v', 32, pp_thunk_transmission, 'g' };
