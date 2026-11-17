/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : sfx_stop
 *   ROM addr : 0x800B2658   size: 396 bytes   image: game (0x80086A50)
 *   subsystem: audio
 *   source   : SFRush2049-decomp/src/blob/sfx_stop.c (byte-matched; lock src/blob/sfx_stop.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/audio/sfx_stop.c (see docs/058). */
#include "pp_rt.h"

void pp_sfx_stop(s16 part, s16 car, s16 tex);

/* sfx_stop @ 0x800B2658: mechanically ported by port.py */
void pp_sfx_stop(s16 part, s16 car, s16 tex)
{
    PP_FRAME(_fp, 8);
    {
        u32 p;
        u32 t;
        s16 mask;
        if (tex < -1 || tex >= 11)
            {
                return;
            }
        switch ((s32)car)
            {
                case 0:
                    mask = 1;
                break;
                case 1:
                    mask = 2;
                break;
                case 2:
                    mask = 4;
                break;
                case 3:
                    mask = 8;
                break;
            }
        if (tex == -1)
            {
                pp_call_v(0x8008AE8Cu, "iii", "scene_node_hide", 3, pp_ai((u32)pp_ld_s32(0x80139320u + (u32)(car * 13 + part) * 64u + 20 /*.model*/)), pp_ai(0), pp_ai((u32)(s32)mask));
            }
        else
            {
                t = pp_call_i(0x800B24ECu, "iiiii", "MBOX_FindTexture_Err", 5, pp_ai(pp_ld_u32(0x8011B438u + (u32)tex * 4u)), pp_ai(_fp + 0), pp_ai(0), pp_ai((u32)(s8)(pp_ld_u8(0x80140BDCu) - 1)), pp_ai(1));
                p = 0x80139320u + (u32)(car * 13 + part) * 64u;
                pp_call_v(0x8008D870u, "iii", "scene_node_tex_set", 3, pp_ai((u32)(s16)pp_ld_s32(p + 20 /*.model*/)), pp_ai(t), pp_ai((u32)-1));
                pp_call_v(0x8008B0D8u, "iii", "scene_node_show", 3, pp_ai((u32)pp_ld_s32(p + 20 /*.model*/)), pp_ai(0), pp_ai((u32)(s32)mask));
            }
    }
}

PPRet pp_thunk_sfx_stop(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_sfx_stop((s16)a[0].v.i, (s16)a[1].v.i, (s16)a[2].v.i);
    return r;
}
const PPPortInfo pp_info_sfx_stop = { "sfx_stop", 0x800B2658u, "iii", 'v', 32, pp_thunk_sfx_stop, 'g' };
