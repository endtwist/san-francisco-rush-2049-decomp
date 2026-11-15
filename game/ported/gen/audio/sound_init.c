/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : sound_init
 *   ROM addr : 0x800A4934   size: 400 bytes   image: game (0x80086A50)
 *   subsystem: audio
 *   source   : SFRush2049-decomp/src/blob/groups/gfx_modes/init.c (byte-matched; lock src/blob/groups/gfx_modes/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/sound_init.c (see docs/058). */
#include "pp_rt.h"

void pp_sound_init(void);

/* sound_init @ 0x800A4934: mechanically ported by port.py */
void pp_sound_init(void)
{
    {
        if ((pp_ld_u32(0x80149438u) == ((u32)(0))))
            {
                pp_st_u32(0x8012E608u, ((u32)(0)));
                pp_st_s32(0x8012E60Cu, 0);
                pp_st_s32(0x8012E668u, 0);
                pp_st_s32(0x8012E610u, (pp_ld_s32(0x8002AFC0u) - 1));
                pp_st_s32(0x8012E674u, (pp_ld_s32(0x8002AFC4u) - 1));
                pp_st_s16(0x8012E67Au, ((s16)(0)));
                pp_st_u8(0x8011EACFu, ((u8)(255)));
                pp_st_u32(0x8012E684u, ((u32)(0)));
                pp_st_s64(0x8012E688u, ((s64)(0)));
                if ((({ u32 _t1 = 0x8012E6C0u; s32 _o = pp_ld_s32(_t1); s32 _n = (s32)(_o + 1); pp_st_s32(_t1, _n); _n; }) >= 2))
                    pp_st_s32(0x8012E6C0u, 0);
                pp_st_u32(0x80149438u, (0x80124FE8u + (u32)(pp_ld_s32(0x8012E6C0u)) * 19200u));
                pp_st_s32(0x8014A248u, (-1));
                pp_st_s32(0x8012E680u, (-1));
                pp_st_s32(0x8012E6D0u, 0);
                {
                    u32 _g = (u32)(((u32)((({ u32 _t2 = 0x80149438u; u32 _o = pp_ld_u32(_t2); u32 _n = (u32)(_o + 8); pp_st_u32(_t2, _n); _o; })))));
                    pp_st_u32(((_g + 0 /*.words*/) + 0 /*.w0*/), (((u32)(((((((u32)((249))) & ((u32)(((((1 << (8))) - 1)))))) << (24)))))));
                    pp_st_u32(((_g + 0 /*.words*/) + 4 /*.w1*/), ((u32)((((((((u32)(((((((u32)((0))) & ((u32)(((((1 << (8))) - 1)))))) << (24)))))) | (((u32)(((((((u32)((0))) & ((u32)(((((1 << (8))) - 1)))))) << (16))))))) | (((u32)(((((((u32)((0))) & ((u32)(((((1 << (8))) - 1)))))) << (8))))))) | (((u32)(((((((u32)((16))) & ((u32)(((((1 << (8))) - 1)))))) << (0)))))))))));
                }
                ;
                {
                    u32 _g = (u32)(((u32)((({ u32 _t3 = 0x80149438u; u32 _o = pp_ld_u32(_t3); u32 _n = (u32)(_o + 8); pp_st_u32(_t3, _n); _o; })))));
                    pp_st_u32(((_g + 0 /*.words*/) + 0 /*.w0*/), (((u32)(((((((u32)((231))) & ((u32)(((((1 << (8))) - 1)))))) << (24)))))));
                    pp_st_u32(((_g + 0 /*.words*/) + 4 /*.w1*/), ((u32)(0)));
                }
                ;
                {
                    u32 _g = (u32)(((u32)((({ u32 _t4 = 0x80149438u; u32 _o = pp_ld_u32(_t4); u32 _n = (u32)(_o + 8); pp_st_u32(_t4, _n); _o; })))));
                    pp_st_u32(((_g + 0 /*.words*/) + 0 /*.w0*/), ((((((u32)(((((((u32)((227))) & ((u32)(((((1 << (8))) - 1)))))) << (24)))))) | (((u32)(((((((u32)((((32 - (19)) - (1))))) & ((u32)(((((1 << (8))) - 1)))))) << (8))))))) | (((u32)(((((((u32)((((1) - 1)))) & ((u32)(((((1 << (8))) - 1)))))) << (0)))))))));
                    pp_st_u32(((_g + 0 /*.words*/) + 4 /*.w1*/), ((u32)((((0 << 19))))));
                }
                ;
                {
                    u32 _g = (u32)(((u32)((({ u32 _t5 = 0x80149438u; u32 _o = pp_ld_u32(_t5); u32 _n = (u32)(_o + 8); pp_st_u32(_t5, _n); _o; })))));
                    pp_st_u32(((_g + 0 /*.words*/) + 0 /*.w0*/), ((((u32)(((((((u32)((217))) & ((u32)(((((1 << (8))) - 1)))))) << (24)))))) | (((u32)(((((((u32)(((~((u32)(((-1)))))))) & ((u32)(((((1 << (24))) - 1)))))) << (0))))))));
                    pp_st_u32(((_g + 0 /*.words*/) + 4 /*.w1*/), ((u32)((0))));
                }
                ;
                pp_call_v(0x80086A50u, "i", "func_80086A50", 1, pp_ai((u32)(1)));
                if ((pp_ld_s32(0x8002AFC4u) >= 221))
                    pp_call_v(0x800878E0u, "i", "func_800878E0", 1, pp_ai((u32)(((u32)(32768)))));
            }
    }
}

PPRet pp_thunk_sound_init(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_sound_init();
    return r;
}
const PPPortInfo pp_info_sound_init = { "sound_init", 0x800A4934u, "", 'v', 32, pp_thunk_sound_init, 'g' };
