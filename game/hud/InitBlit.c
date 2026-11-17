/*
 * InitBlit — fills a blit record from its texture name.
 *
 * A blit's name 0 gives an empty blit with the placeholder image 0x80110664, name -1 a blit with no image; any other name is
 * looked up with MBOX_FindTexture_Err and the blit takes the texture's width and height. In every case the state is cleared, alpha is
 * 255 and the top, bottom, left, right and colour crop values are -1.
 *
 * ROM: 0x800B362C (216 bytes)
 */
#include "pp_rt.h"

void pp_InitBlit(u32 blit);

void pp_InitBlit(u32 blit)
{
    {
        if (pp_ld_u32(blit + 0 /*Blit.name*/) == 0)
            {
                pp_st_s16(blit + 12 /*Blit.texIndex*/, 0);
                pp_st_u32(blit + 8 /*Blit.info*/, 0);
                pp_st_u16(blit + 20 /*Blit.width*/, 0);
                pp_st_u16(blit + 22 /*Blit.height*/, 0);
                pp_st_u32(blit + 4 /*Blit.image*/, 0x80110664u);
            }
        else
            if (pp_ld_u32(blit + 0 /*Blit.name*/) == (u32)-1)
                {
                    pp_st_s16(blit + 12 /*Blit.texIndex*/, 0);
                    pp_st_u32(blit + 8 /*Blit.info*/, 0);
                    pp_st_u16(blit + 20 /*Blit.width*/, 0);
                    pp_st_u16(blit + 22 /*Blit.height*/, 0);
                    pp_st_u32(blit + 4 /*Blit.image*/, 0);
                }
            else
                {
                    pp_st_u32(blit + 8 /*Blit.info*/, pp_call_i(0x800B24ECu, "iiiii", "MBOX_FindTexture_Err", 5, pp_ai(pp_ld_u32(blit + 0 /*Blit.name*/)), pp_ai(blit + 12 /*Blit.texIndex*/), pp_ai(0), pp_ai((u32)(s8)(pp_ld_u8(0x80140BDCu) - 1)), pp_ai(1)));
                    pp_st_u16(blit + 20 /*Blit.width*/, pp_ld_u16(pp_ld_u32(blit + 8 /*Blit.info*/) + 16 /*TexDef.width*/));
                    pp_st_u16(blit + 22 /*Blit.height*/, pp_ld_u16(pp_ld_u32(blit + 8 /*Blit.info*/) + 18 /*TexDef.height*/));
                    pp_st_u32(blit + 4 /*Blit.image*/, 0);
                }
        pp_st_u16(blit + 18 /*Blit.state*/, 0);
        pp_st_u8(blit + 24 /*Blit.alpha*/, 255);
        pp_st_s16(blit + 28 /*Blit.top*/, -1);
        pp_st_s16(blit + 30 /*Blit.bot*/, -1);
        pp_st_s16(blit + 32 /*Blit.left*/, -1);
        pp_st_s16(blit + 34 /*Blit.right*/, -1);
        pp_st_s16(blit + 36 /*Blit.color*/, -1);
    }
}

PPRet pp_thunk_InitBlit(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_InitBlit(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_InitBlit = { "InitBlit", 0x800B362Cu, "i", 'v', 32, pp_thunk_InitBlit, 'g' };
