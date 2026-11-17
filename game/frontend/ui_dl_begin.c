/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : sound_init
 *   ROM addr : 0x800A4934   size: 400 bytes   image: game (0x80086A50)
 *   subsystem: audio
 *   source   : SFRush2049-decomp/src/blob/groups/gfx_modes/init.c (byte-matched; lock src/blob/groups/gfx_modes/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/frontend/ui_dl_begin.c (see docs/058). */
#include "pp_rt.h"

void pp_ui_dl_begin(void);

/* sound_init @ 0x800A4934: mechanically ported by port.py */
void pp_ui_dl_begin(void)
{
    {
        if (pp_ld_u32(0x80149438u) == 0)
            {
                pp_st_u32(0x8012E608u, 0);
                pp_st_s32(0x8012E60Cu, 0);
                pp_st_s32(0x8012E668u, 0);
                pp_st_s32(0x8012E610u, pp_ld_s32(0x8002AFC0u) - 1);
                pp_st_s32(0x8012E674u, pp_ld_s32(0x8002AFC4u) - 1);
                pp_st_s16(0x8012E67Au, 0);
                pp_st_u8(0x8011EACFu, 255);
                pp_st_u32(0x8012E684u, 0);
                pp_st_s64(0x8012E688u, 0);
                if (({ u32 _t1 = 0x8012E6C0u; s32 _o = pp_ld_s32(_t1); s32 _n = _o + 1; pp_st_s32(_t1, _n); _n; }) >= 2)
                    pp_st_s32(0x8012E6C0u, 0);
                pp_st_u32(0x80149438u, 0x80124FE8u + (u32)pp_ld_s32(0x8012E6C0u) * 19200u);
                pp_st_s32(0x8014A248u, -1);
                pp_st_s32(0x8012E680u, -1);
                pp_st_s32(0x8012E6D0u, 0);
                {
                    u32 _g = ({ u32 _t2 = 0x80149438u; u32 _o = pp_ld_u32(_t2); u32 _n = _o + 8; pp_st_u32(_t2, _n); _o; });
                    pp_st_u32(_g + 0 /*.words*/ + 0 /*.w0*/, (249 & (u32)((1 << 8) - 1)) << 24);
                    pp_st_u32(_g + 0 /*.words*/ + 4 /*.w1*/, ((0 & (u32)((1 << 8) - 1)) << 24) | ((0 & (u32)((1 << 8) - 1)) << 16) | ((0 & (u32)((1 << 8) - 1)) << 8) | ((16 & (u32)((1 << 8) - 1)) << 0));
                }
                ;
                {
                    u32 _g = ({ u32 _t3 = 0x80149438u; u32 _o = pp_ld_u32(_t3); u32 _n = _o + 8; pp_st_u32(_t3, _n); _o; });
                    pp_st_u32(_g + 0 /*.words*/ + 0 /*.w0*/, (231 & (u32)((1 << 8) - 1)) << 24);
                    pp_st_u32(_g + 0 /*.words*/ + 4 /*.w1*/, 0);
                }
                ;
                {
                    u32 _g = ({ u32 _t4 = 0x80149438u; u32 _o = pp_ld_u32(_t4); u32 _n = _o + 8; pp_st_u32(_t4, _n); _o; });
                    pp_st_u32(_g + 0 /*.words*/ + 0 /*.w0*/, ((227 & (u32)((1 << 8) - 1)) << 24) | (((32 - 19 - 1) & (u32)((1 << 8) - 1)) << 8) | (((1 - 1) & (u32)((1 << 8) - 1)) << 0));
                    pp_st_u32(_g + 0 /*.words*/ + 4 /*.w1*/, 0 << 19);
                }
                ;
                {
                    u32 _g = ({ u32 _t5 = 0x80149438u; u32 _o = pp_ld_u32(_t5); u32 _n = _o + 8; pp_st_u32(_t5, _n); _o; });
                    pp_st_u32(_g + 0 /*.words*/ + 0 /*.w0*/, ((217 & (u32)((1 << 8) - 1)) << 24) | ((~(u32)-1 & ((1 << 24) - 1)) << 0));
                    pp_st_u32(_g + 0 /*.words*/ + 4 /*.w1*/, 0);
                }
                ;
                pp_call_v(0x80086A50u, "i", "ui_draw_mode_set", 1, pp_ai(1));
                if (pp_ld_s32(0x8002AFC4u) >= 221)
                    pp_call_v(0x800878E0u, "i", "ui_draw_flags_set", 1, pp_ai(32768));
            }
    }
}

PPRet pp_thunk_ui_dl_begin(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_ui_dl_begin();
    return r;
}
const PPPortInfo pp_info_ui_dl_begin = { "ui_dl_begin", 0x800A4934u, "", 'v', 32, pp_thunk_ui_dl_begin, 'g' };
