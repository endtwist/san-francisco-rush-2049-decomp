/*
 * car_model_texture_get — returns the texture id of a car's model.
 *
 * For kind 13 it returns the fixed entry at 0x801428FA, otherwise the u16
 * entry of the table at 0x801427C0 for player * 3.
 *
 * ROM: 0x80092B80 (72 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"

u16 car_model_texture_get(s16 car, u8 part);

/* car_model_texture_get @ 0x80092B80 */
u16 car_model_texture_get(s16 car, u8 part)
{
    if (part == 13)
        return texframes[157].tex_id_0;
    return NAT_AT(texframes, car * 3).tex_id_0;
}

PPRet pp_thunk_car_model_texture_get(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)car_model_texture_get((s16)a[0].v.i, (u8)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_car_model_texture_get = { "car_model_texture_get", 0x80092B80u, "ii", 'i', 32, pp_thunk_car_model_texture_get, 'g' };
