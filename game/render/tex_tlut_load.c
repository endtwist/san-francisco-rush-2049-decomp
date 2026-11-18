/*
 * tex_tlut_load — appends the palette load commands for a texture.
 *
 * Appends the commands that load a texture's palette to the display list
 * whose write pointer is at `gfxp`, unless the same palette table is already
 * loaded. The table pointer is at +20 of the texture record and the entry range
 * is bytes +16 (first) to +17 (last). The loaded table is remembered at
 * 0x8017A4B0 and is reloaded anyway while 0x80161430 is non-zero. Six commands
 * are written: G_SETTIMG of the table, tile sync, G_SETTILE at TMEM address
 * 256 + first, load sync, G_LOADTLUT of last - first + 1 entries, pipe sync.
 *
 * ROM: 0x80099B30 (204 bytes)
 */
#include "pp_rt.h"
#include "state.h"

void pp_tex_tlut_load(u32 gfxp, u32 tex);

void pp_tex_tlut_load(u32 gfxp, u32 tex)
{
    {
        u32 gfx = pp_ld_u32(gfxp);
        if (LD(g_track_render.last_palette_table) != pp_ld_s32(tex + 20 /*.table*/) || pp_ld_u32(0x80161430u) != 0)
            {
                ST(g_track_render.last_palette_table, pp_ld_s32(tex + 20 /*.table*/));
                {
                    {
                        u32 _g = ({ u32 _o = gfx; gfx += 8u; _o; });
                        pp_st_u32(_g + 0 /*.words*/ + 0 /*.w0*/, ((253 & (u32)((1 << 8) - 1)) << 24) | ((0 & (u32)((1 << 3) - 1)) << 21) | ((2 & (u32)((1 << 2) - 1)) << 19) | (((1 - 1) & (u32)((1 << 12) - 1)) << 0));
                        pp_st_u32(_g + 0 /*.words*/ + 4 /*.w1*/, (u32)pp_ld_s32(tex + 20 /*.table*/));
                    }
                    ;
                    {
                        u32 _g = ({ u32 _o = gfx; gfx += 8u; _o; });
                        pp_st_u32(_g + 0 /*.words*/ + 0 /*.w0*/, (232 & (u32)((1 << 8) - 1)) << 24);
                        pp_st_u32(_g + 0 /*.words*/ + 4 /*.w1*/, 0);
                    }
                    ;
                    {
                        u32 _g = ({ u32 _o = gfx; gfx += 8u; _o; });
                        pp_st_u32(_g + 0 /*.words*/ + 0 /*.w0*/, ((245 & (u32)((1 << 8) - 1)) << 24) | ((0 & (u32)((1 << 3) - 1)) << 21) | ((0 & (u32)((1 << 2) - 1)) << 19) | ((0 & (u32)((1 << 9) - 1)) << 9) | (((u32)(256 + pp_ld_u8(tex + 16 /*.first*/)) & ((1 << 9) - 1)) << 0));
                        pp_st_u32(_g + 0 /*.words*/ + 4 /*.w1*/, ((7 & (u32)((1 << 3) - 1)) << 24) | ((0 & (u32)((1 << 4) - 1)) << 20) | ((0 & (u32)((1 << 2) - 1)) << 18) | ((0 & (u32)((1 << 4) - 1)) << 14) | ((0 & (u32)((1 << 4) - 1)) << 10) | ((0 & (u32)((1 << 2) - 1)) << 8) | ((0 & (u32)((1 << 4) - 1)) << 4) | ((0 & (u32)((1 << 4) - 1)) << 0));
                    }
                    ;
                    {
                        u32 _g = ({ u32 _o = gfx; gfx += 8u; _o; });
                        pp_st_u32(_g + 0 /*.words*/ + 0 /*.w0*/, (230 & (u32)((1 << 8) - 1)) << 24);
                        pp_st_u32(_g + 0 /*.words*/ + 4 /*.w1*/, 0);
                    }
                    ;
                    {
                        u32 _g = ({ u32 _o = gfx; gfx += 8u; _o; });
                        pp_st_u32(_g + 0 /*.words*/ + 0 /*.w0*/, (240 & (u32)((1 << 8) - 1)) << 24);
                        pp_st_u32(_g + 0 /*.words*/ + 4 /*.w1*/, ((7 & (u32)((1 << 3) - 1)) << 24) | (((u32)(pp_ld_u8(tex + 17 /*.last*/) - pp_ld_u8(tex + 16 /*.first*/) + 1 - 1) & ((1 << 10) - 1)) << 14));
                    }
                    ;
                    {
                        u32 _g = ({ u32 _o = gfx; gfx += 8u; _o; });
                        pp_st_u32(_g + 0 /*.words*/ + 0 /*.w0*/, (231 & (u32)((1 << 8) - 1)) << 24);
                        pp_st_u32(_g + 0 /*.words*/ + 4 /*.w1*/, 0);
                    }
                    ;
                }
                ;
                pp_st_u32(gfxp, gfx);
            }
    }
}

PPRet pp_thunk_tex_tlut_load(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_tex_tlut_load(a[0].v.i, a[1].v.i);
    return r;
}
const PPPortInfo pp_info_tex_tlut_load = { "tex_tlut_load", 0x80099B30u, "ii", 'v', 32, pp_thunk_tex_tlut_load, 'g' };
