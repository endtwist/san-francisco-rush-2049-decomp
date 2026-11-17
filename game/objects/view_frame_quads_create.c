/*
 * view_frame_quads_create — creates the four per-view quads and their blit list.
 *
 * For each of four views it looks up a texture, builds a quad from the
 * rectangle in the table at 0x80114264 (selected by player count, 56 bytes per
 * view, scaled by 1025) and allocates a primitive list into 0x80114628[i]. When
 * 0x8011463C[players - 1] is 1 the points are rewritten as shorts. It ends by
 * creating a multi-blit from one of two lists (HUD flag 128 chooses).
 *
 * ROM: 0x800B8374 (732 bytes)
 */
#include "pp_rt.h"

void pp_view_frame_quads_create(void);

/* view_frame_quads_create @ 0x800B8374 */
void pp_view_frame_quads_create(void)
{
    PP_FRAME(_fp, 56);
    {
        s32 i;
        s32 k;
        f32 scale;
        f32 left;
        f32 top;
        f32 right;
        f32 bottom;
        u32 list;
        pp_st_s32(0x801391E4u, 1025);
        for (i = 0; i < 4; i++)
            {
                pp_copy(_fp + 52, 0x8011464Cu, 4u);
                pp_st_u32(0x80114638u, pp_call_i(0x800B24ECu, "iiiii", "MBOX_FindTexture_Err", 5, pp_ai(0x801202E8u), pp_ai(_fp + 48), pp_ai(0), pp_ai((u32)(s8)(pp_ld_u8(0x80140BDCu) - 1)), pp_ai(1)));
                scale = (f32)pp_ld_s32(0x801391E4u);
                right = pp_ld_f32(0x80114264u + (u32)(pp_ld_s16(0x80151AD0u) - 1) * 224u + 0 /*.slot*/ + (u32)i * 56u + 0 /*.rect*/ + 1 * 4u) * scale;
                bottom = pp_ld_f32(0x80114264u + (u32)(pp_ld_s16(0x80151AD0u) - 1) * 224u + 0 /*.slot*/ + (u32)i * 56u + 0 /*.rect*/ + 3 * 4u) * scale;
                left = pp_ld_f32(0x80114264u + (u32)(pp_ld_s16(0x80151AD0u) - 1) * 224u + 0 /*.slot*/ + (u32)i * 56u + 0 /*.rect*/ + 0 * 4u) * scale;
                top = pp_ld_f32(0x80114264u + (u32)(pp_ld_s16(0x80151AD0u) - 1) * 224u + 0 /*.slot*/ + (u32)i * 56u + 0 /*.rect*/ + 2 * 4u) * scale;
                pp_st_f32(_fp + 0 + 0 * 4u, right);
                pp_st_f32(_fp + 0 + 1 * 4u, bottom);
                pp_st_f32(_fp + 0 + 2 * 4u, scale);
                pp_st_f32(_fp + 0 + 3 * 4u, left);
                pp_st_f32(_fp + 0 + 4 * 4u, bottom);
                pp_st_f32(_fp + 0 + 5 * 4u, scale);
                pp_st_f32(_fp + 0 + 6 * 4u, left);
                pp_st_f32(_fp + 0 + 7 * 4u, top);
                pp_st_f32(_fp + 0 + 8 * 4u, scale);
                pp_st_f32(_fp + 0 + 9 * 4u, right);
                pp_st_f32(_fp + 0 + 10 * 4u, top);
                pp_st_f32(_fp + 0 + 11 * 4u, scale);
                pp_st_u32(0x80114628u + (u32)i * 4u, pp_call_i(0x800A78BCu, "iiiiii", "prim_alloc", 6, pp_ai(4), pp_ai(_fp + 0), pp_ai(pp_ld_u16(_fp + 48)), pp_ai(_fp + 52), pp_ai(pp_ld_u32(0x801145D4u + (u32)pp_ld_s16(0x80151AD0u) * 16u + (u32)i * 4u) | 4624), pp_ai(1)));
                ({ u32 _t1 = pp_ld_u32(0x80114628u + (u32)i * 4u) + 2 /*.flags*/; pp_st_u16(_t1, (u16)(pp_ld_u16(_t1) & 32767)); });
                if (pp_ld_s32(0x8011463Cu + (u32)(pp_ld_s16(0x80151AD0u) - 1) * 4u) == 1)
                    {
                        list = pp_ld_u32(0x80114628u + (u32)i * 4u);
                        for (k = 0; k < pp_ld_s16(list + 0 /*.count*/); k++)
                            {
                                pp_st_s16(list + 20 /*.pts*/ + (u32)k * 20u + 0 /*.x*/, pp_f2i_s16(pp_ld_f32(0x80114264u + (u32)(pp_ld_s16(0x80151AD0u) - 1) * 224u + 0 /*.slot*/ + (u32)i * 56u + 24 /*.xs*/ + (u32)k * 4u)));
                                pp_st_s16(list + 20 /*.pts*/ + (u32)k * 20u + 2 /*.y*/, pp_f2i_s16(pp_ld_f32(0x80114264u + (u32)(pp_ld_s16(0x80151AD0u) - 1) * 224u + 0 /*.slot*/ + (u32)i * 56u + 40 /*.ys*/ + (u32)k * 4u)));
                            }
                    }
            }
        if (pp_ld_u32(0x801174B4u) & 128)
            {
                pp_st_u32(0x80114624u, pp_call_i(0x800B37E8u, "iiii", "NewMultiBlit", 4, pp_ai(0), pp_ai(0), pp_ai(0x8011421Cu), pp_ai(2)));
            }
        else
            {
                pp_st_u32(0x80114624u, pp_call_i(0x800B37E8u, "iiii", "NewMultiBlit", 4, pp_ai(0), pp_ai(0), pp_ai(0x801141D4u), pp_ai(2)));
            }
    }
}

PPRet pp_thunk_view_frame_quads_create(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_view_frame_quads_create();
    return r;
}
const PPPortInfo pp_info_view_frame_quads_create = { "view_frame_quads_create", 0x800B8374u, "", 'v', 32, pp_thunk_view_frame_quads_create, 'g' };
