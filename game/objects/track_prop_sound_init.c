/*
 * track_prop_sound_init — effect-node callback that sets up a track prop.
 *
 * With mode 0 the node is freed. While 0x801170FC is 0, on the first run (model
 * flag bit 1 clear) it picks 2, 1 or 0 from whether the model name contains
 * "BLU", "GRN" or neither, loads a sound bank for that colour (res_palette_find)
 * and stores it in the model's resource record (+56 of the 68-byte entry at
 * 0x8012E700), reads the team number that follows "_OFF" in the name (0 if
 * absent) into obj+4, and sets the flag. Every run it sets the object's
 * callback (+20) to 0x80094888 and clears +16.
 *
 * ROM: 0x8010D85C (368 bytes)
 */
#include "pp_rt.h"

void pp_track_prop_sound_init(u32 obj, s16 mode);

/* NOTE: string "_OFF": 22 copies in the image; the retail code of track_prop_sound_init addresses 0x80121DA8 */

/* NOTE: string "GRN": 9 copies in the image; the retail code of track_prop_sound_init addresses 0x80121DA4 */

/* NOTE: string "BLU" located in dump at 0x80121DA0 */

/* track_prop_sound_init @ 0x8010D85C */
void pp_track_prop_sound_init(u32 obj, s16 mode)
{
    PP_FRAME(_fp, 24);
    {
        u32 name;
        u32 m;
        u32 p;
        s32 i;
        s32 r;
        s32 b0;
        if (mode == 0)
            {
                pp_call_v(0x8009079Cu, "ii", "effect_node_free", 2, pp_ai(obj), pp_ai(1));
                return;
            }
        if (pp_ld_s32(0x801170FCu) != 0)
            {
                return;
            }
        m = pp_ld_u32(obj + 12 /*Obj.model*/);
        if (!(pp_ld_u8(m + 4 /*Model.flags*/) & 1))
            {
                name = pp_ld_u32(m + 108 /*Model.name*/);
                pp_st_s16(m + 90 /*Model.f5A*/, 10);
                if (pp_call_i(0x800A464Cu, "ii", "strstr", 2, pp_ai(name), pp_ai(0x80121DA0u)) != 0)
                    {
                        i = 2;
                    }
                else
                    if (pp_call_i(0x800A464Cu, "ii", "strstr", 2, pp_ai(name), pp_ai(0x80121DA4u)) != 0)
                        {
                            i = 1;
                        }
                    else
                        {
                            i = 0;
                        }
                r = (s32)pp_call_i(0x800B0F68u, "iiiii", "res_palette_find", 5, pp_ai(pp_ld_u32(0x80118E08u + (u32)i * 4u)), pp_ai(_fp + 16), pp_ai(0), pp_ai((u32)(s32)(s8)(pp_ld_u8(0x80140BDCu) - 1)), pp_ai(1));
                i = pp_ld_s16(m + 14 /*Model.id*/);
                pp_st_s32(0x8012E700u + (u32)i * 68u + 56 /*Ent.sound*/, r);
                p = pp_call_i(0x800A464Cu, "ii", "strstr", 2, pp_ai(pp_ld_u32(m + 108 /*Model.name*/)), pp_ai(0x80121DA8u));
                if (p != 0)
                    {
                        i = (s8)(pp_ld_u8(p + 4 * 1u) - 48);
                    }
                else
                    {
                        i = 0;
                    }
                pp_st_s16(obj + 4 /*Obj.team*/, (s16)i);
                pp_st_u8(m + 4 /*Model.flags*/, (u8)(pp_ld_u8(m + 4 /*Model.flags*/) | 1));
            }
        pp_st_u32(obj + 20 /*Obj.fn*/, 0x80094888u);
        pp_st_f32(obj + 16 /*Obj.f10*/, 0.0f);
    }
}

PPRet pp_thunk_track_prop_sound_init(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_track_prop_sound_init(a[0].v.i, (s16)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_track_prop_sound_init = { "track_prop_sound_init", 0x8010D85Cu, "ii", 'v', 32, pp_thunk_track_prop_sound_init, 'g' };
