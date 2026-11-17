/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : car_model_texture_get
 *   ROM addr : 0x80092B80   size: 72 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_80092B80.c (byte-matched; lock src/blob/func_80092B80.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/render/car_model_texture_get.c (see docs/058). */
#include "pp_rt.h"

u16 pp_car_model_texture_get(s16 arg0, u8 arg1);

/* car_model_texture_get @ 0x80092B80: mechanically ported by port.py */
u16 pp_car_model_texture_get(s16 arg0, u8 arg1)
{
    {
        if (arg1 == 13)
            {
                return pp_ld_u16(0x801428FAu);
            }
        return pp_ld_u16(0x801427C0u + (u32)(arg0 * 3) * 2u);
    }
}

PPRet pp_thunk_car_model_texture_get(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_car_model_texture_get((s16)a[0].v.i, (u8)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_car_model_texture_get = { "car_model_texture_get", 0x80092B80u, "ii", 'i', 16, pp_thunk_car_model_texture_get, 'g' };
