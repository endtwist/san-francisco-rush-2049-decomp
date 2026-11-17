/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : graphics_chunk_b
 *   ROM addr : 0x800F4B8C   size: 520 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/graphics_chunk_b.c (byte-matched; lock src/blob/graphics_chunk_b.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/render/graphics_chunk_b.c (see docs/058). */
#include "pp_rt.h"

void pp_graphics_chunk_b(void);

/* graphics_chunk_b @ 0x800F4B8C: mechanically ported by port.py */
void pp_graphics_chunk_b(void)
{
    {
        s32 player;
        s32 which;
        s32 table = pp_ld_s8(0x8014978Cu) - 18;
        u32 record;
        u32 stats;
        u32 model;
        for (player = 0; player < pp_ld_s16(0x8014A108u); player++)
            {
                record = 0x8014A118u + (u32)player * 76u;
                if (pp_ld_u32(record + 72 /*Player.handle*/) == 0)
                    pp_st_u32(record + 72 /*Player.handle*/, 0x80146150u + pp_ld_u8(record + 1 /*Player.selector*/) * 4u);
                if (pp_ld_u32(pp_ld_u32(pp_ld_u32(record + 72 /*Player.handle*/) + 0 /*Handle.object*/) + 44 /*Object.resource*/) == 0)
                    return;
                for (which = 0; which < 2; which++)
                    {
                        if (which == 0)
                            stats = pp_ld_u32(pp_ld_u32(pp_ld_u32(pp_ld_u32(record + 72 /*Player.handle*/) + 0 /*Handle.object*/) + 44 /*Object.resource*/) + 0 /*Resource.data*/) + (u32)(table * 24) * 1u + 1644 * 1u;
                        else
                            stats = 0x801515F8u + (u32)table * 24u;
                        model = 0x80152818u + pp_ld_u8(record + 0 /*Player.index*/) * 952u;
                        pp_st_f32(stats + 8 /*Stats24.total*/, pp_ld_f32(stats + 8 /*Stats24.total*/) + pp_ld_f32(model + 240 /*Model952.time*/));
                        pp_st_u16(stats + 12 /*Stats24.count*/, (u16)(pp_ld_u16(stats + 12 /*Stats24.count*/) + 1));
                        if (pp_ld_u8(0x80144018u + (u32)player * 1u) == 1)
                            {
                                pp_st_u16(stats + 14 /*Stats24.finished*/, (u16)(pp_ld_u16(stats + 14 /*Stats24.finished*/) + 1));
                                if (pp_ld_f32(stats + 4 /*Stats24.minimum*/) == 0.0f || pp_ld_f32(model + 240 /*Model952.time*/) < pp_ld_f32(stats + 4 /*Stats24.minimum*/))
                                    pp_st_f32(stats + 4 /*Stats24.minimum*/, pp_ld_f32(model + 240 /*Model952.time*/));
                            }
                        pp_st_u16(stats + 16 /*Stats24.sum*/, (u16)(pp_ld_u16(stats + 16 /*Stats24.sum*/) + pp_ld_u16(record + 64 /*Player.count*/)));
                        if (pp_ld_s8(0x80142760u))
                            {
                                pp_st_u16(stats + 18 /*Stats24.enabled*/, (u16)(pp_ld_u16(stats + 18 /*Stats24.enabled*/) + 1));
                                if (pp_ld_u8(0x80144018u + (u32)player * 1u) == 1)
                                    pp_st_u16(stats + 20 /*Stats24.enabled_finished*/, (u16)(pp_ld_u16(stats + 20 /*Stats24.enabled_finished*/) + 1));
                            }
                    }
                pp_call_v(0x800CD8ECu, "ii", "profile_stats_commit", 2, pp_ai(pp_ld_u32(record + 72 /*Player.handle*/)), pp_ai((u8)pp_ld_s8(0x8014978Cu)));
            }
    }
}

PPRet pp_thunk_graphics_chunk_b(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_graphics_chunk_b();
    return r;
}
const PPPortInfo pp_info_graphics_chunk_b = { "graphics_chunk_b", 0x800F4B8Cu, "", 'v', 32, pp_thunk_graphics_chunk_b, 'g' };
