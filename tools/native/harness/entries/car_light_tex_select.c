/*
 * car_light_tex_select -- hand entry of the harness (tools/native/harness/entries/README).
 *
 * A CarSlot has no member at its N64 offset 0, so the address of a slot is no member boundary and the generated entry would pass a token: the entry
 * takes the native pointer of the index member (N64 +8, a member boundary) and steps back to the start of the native record.
 */
#include "../tools/native/harness/nat_ser.h"
#include "../tools/native/harness/nat_thunk.h"
#include "car_native.h"

void car_light_tex_select(const CarSlot *slot, s16 flag);

static PPRet dc_thunk_car_light_tex_select(const PPArg *a)
{
    PPRet r;

    memset(&r, 0, sizeof r);
    car_light_tex_select((const CarSlot *)((u8 *)nat_ptr(a[0].v.i + 8) - offsetof(CarSlot, index)), (s16)a[1].v.i);
    return r;
}
const PPPortInfo dc_info_car_light_tex_select = { "car_light_tex_select", 0x8008BEA4u, "ii", 'v', 32, dc_thunk_car_light_tex_select, 'g' };
