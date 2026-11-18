/*
 * car_model_texture_get — returns the texture id of a car's model.
 *
 * For kind 13 it returns the fixed entry at 0x801428FA, otherwise the u16
 * entry of the table at 0x801427C0 for player * 3.
 *
 * ROM: 0x80092B80 (72 bytes)
 */
#include "pp_rt.h"
#include "state.h"

u16 pp_car_model_texture_get(s16 arg0, u8 arg1);

/* car_model_texture_get @ 0x80092B80 */
u16 pp_car_model_texture_get(s16 arg0, u8 arg1)
{
    {
        if (arg1 == 13)
            {
                return pp_ld_u16(0x801428FAu);
            }
        return LD(texframes, arg0 * 3, tex_id);
    }
}

PPRet pp_thunk_car_model_texture_get(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_car_model_texture_get((s16)a[0].v.i, (u8)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_car_model_texture_get = { "car_model_texture_get", 0x80092B80u, "ii", 'i', 16, pp_thunk_car_model_texture_get, 'g' };
